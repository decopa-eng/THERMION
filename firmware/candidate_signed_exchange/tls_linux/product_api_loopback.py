"""PF-03: actual read-only SDK root behind a private, mutual-TLS loopback fixture.

This is a test gateway, not an ESP-TLS server or selected product listener.
Only the pinned synthetic reader certificate may submit one canonical HTTP
request per TLS connection. The SDK process is reached via inherited pipes,
never a second TCP port. No real credentials, device identity, or state writes.
"""
import contextlib
import hashlib
import json
import os
import secrets
import select
import socket
import ssl
import subprocess
import threading
import time

LIMIT = 192
DEADLINE_US = 2_000_000
RESPONSE_CHUNK = 64
CAP = b" /api/v1/capabilities HTTP/1.1\r\nHost: thermion.local\r\n\r\n"
REASONS = {200: "OK", 400: "Bad Request", 403: "Forbidden",
           405: "Method Not Allowed", 412: "Precondition Failed",
           413: "Content Too Large", 503: "Service Unavailable"}


def monotonic_us():
    # Shared Linux CLOCK_MONOTONIC, same epoch and units as the SDK fixture.
    return time.monotonic_ns() // 1000


class ConnectionBudget:
    """One immutable accept-time deadline; invalid clock retires the budget.

    Test faults supply a single observation, never a replacement deadline.
    Once retired, even a later valid reading cannot reopen this connection.
    """
    def __init__(self):
        self.last = None
        self.retired = False
        self._override = None
        started = self._read()
        self.deadline = started + DEADLINE_US if started is not None else None
        self.last = started
        self.retired = started is None

    def _read(self):
        try:
            override, self._override = self._override, None
            value = monotonic_us() if override is None else override()
            return value if type(value) is int and 0 <= value < (1 << 64) - DEADLINE_US else None
        except (OSError, ValueError, OverflowError):
            return None

    def fault(self, value):
        # Only the fixture harness calls this; no wire-controlled clock.
        self._override = lambda: value

    def remaining_seconds(self):
        if self.retired:
            return 0
        now = self._read()
        if now is None or now < self.last or now >= self.deadline:
            self.retired = True
            return 0
        self.last = now
        return (self.deadline - now) / 1_000_000


def status_wire(boot, method=b"GET"):
    return (method + b" /api/v1/status HTTP/1.1\r\nHost: thermion.local\r\nIf-Match: \""
            + boot.encode("ascii") + b"-config-unavailable\"\r\n\r\n")


def http(code, length=0, body=b""):
    return (f"HTTP/1.1 {code} {REASONS[code]}\r\nContent-Length: {length}\r\n"
            "Cache-Control: no-store\r\nConnection: close\r\n"
            + ("Content-Type: application/json\r\n" if code == 200 else "")
            + ("Allow: GET, HEAD\r\n" if code == 405 else "") + "\r\n").encode() + body


class Root:
    """One SDK owner for one generated boot identity, with a bounded pipe."""
    def __init__(self, binary, fault=""):
        self.boot = secrets.token_hex(16)
        self.buffer = bytearray()
        self.attempts = self.dispatches = self.posts = self.sink_calls = self.replays = 0
        self.last_turn = None
        self.proc = subprocess.Popen([str(binary)], stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, bufsize=0,
                                     env=dict(os.environ, THM_TLS_CASE="product_api",
                                              THM_PRODUCT_API_BOOT=self.boot,
                                              THM_PRODUCT_API_DEADLINE_FAULT=fault))
        try:
            assert self.line("THERMION_PRODUCT_API_READY ") == self.boot
        except BaseException:
            self.abort()
            raise

    def line(self, prefix):
        deadline = time.monotonic() + 5
        for _ in range(128):
            while b"\n" not in self.buffer:
                remaining = deadline - time.monotonic()
                if remaining <= 0 or not select.select([self.proc.stdout], [], [], remaining)[0]:
                    raise RuntimeError("SDK API pipe deadline")
                part = os.read(self.proc.stdout.fileno(), 4096)
                if not part:
                    raise RuntimeError("SDK API pipe EOF")
                self.buffer.extend(part)
                if len(self.buffer) > 8192:
                    raise RuntimeError("SDK API pipe bound")
            line, _, rest = self.buffer.partition(b"\n")
            self.buffer = bytearray(rest)
            line = line.decode("utf-8", errors="strict")
            if line.startswith(prefix):
                return line[len(prefix):]
            if line.startswith("THERMION_PRODUCT_API_SUMMARY"):
                raise RuntimeError("premature SDK API retirement: "+line)
            if "FAIL" in line or "Abort" in line:
                raise RuntimeError("SDK API owner failure: " + line)
        raise RuntimeError("SDK API log bound")

    def send(self, frame):
        try:
            encoded = frame + b"\n"
            assert self.proc.stdin.write(encoded) == len(encoded)
            self.proc.stdin.flush()
        except OSError as exc:
            raise RuntimeError("private SDK API pipe write failed") from exc

    def request(self, wire, admitted=True, deadline_us=None):
        assert len(wire) <= LIMIT + 1
        if deadline_us is None:
            deadline_us = monotonic_us() + DEADLINE_US
        assert 0 <= deadline_us < (1 << 64)
        # Forward the original acceptance deadline, not a renewed budget.
        self.send((b"R " if admitted else b"U ") +
                  f"{deadline_us:016x} ".encode("ascii") + wire.hex().encode())
        turn = self.line("THERMION_PRODUCT_API_TURN ")
        fields = dict(part.split("=") for part in turn.split())
        assert set(fields) == {"posted", "sink_calls", "replay_refused", "fault", "inhibited"}
        assert all(v in ("0", "1") for v in fields.values()) and fields["inhibited"] == "1"
        self.last_turn = {k: int(v) for k, v in fields.items()}
        assert self.last_turn["posted"] == self.last_turn["sink_calls"] == self.last_turn["replay_refused"]
        self.posts += self.last_turn["posted"]
        self.sink_calls += self.last_turn["sink_calls"]
        self.replays += self.last_turn["replay_refused"]
        code, size, encoded = self.line("THERMION_PRODUCT_API_REPLY ").split(" ")
        code, size = int(code), int(size)
        body = b"" if encoded == "-" else bytes.fromhex(encoded)
        assert code in REASONS and 0 <= size <= 895
        assert (len(body) == size if body else
                code != 200 or wire.startswith(b"HEAD "))
        assert (code == 200 or (size == 0 and not body))
        self.attempts += 1
        self.dispatches += code == 200
        assert code != 200 or self.last_turn["posted"] == 1
        return http(code, size, body)

    def counts(self):
        return self.attempts, self.posts, self.sink_calls, self.replays, self.dispatches

    def stale(self):
        self.send(b"S")
        assert self.line("THERMION_PRODUCT_API_LOCAL_STALE") == ""

    def finish(self, cancel=False):
        if cancel:
            self.proc.stdin.close()
        else:
            self.send(b"Q")
        result = self.line("THERMION_PRODUCT_API_SUMMARY ")
        assert result == (f"attempts={self.attempts} dispatches={self.dispatches} "
                          f"posts={self.posts} sink_calls={self.sink_calls} "
                          f"replays_refused={self.replays} retired=1 inhibited=1")
        assert self.proc.wait(timeout=5) == 0
        self.proc.stdin.close()
        self.proc.stdout.close()
        print("THERMION_PRODUCT_API_OWNER " + result)

    def abort(self):
        if self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait(timeout=5)
        with contextlib.suppress(OSError):
            self.proc.stdin.close()
        self.proc.stdout.close()


@contextlib.contextmanager
def root_owner(binary, cancel=False, fault=""):
    owner = Root(binary, fault)
    try:
        yield owner
        owner.finish(cancel)
    finally:
        owner.abort()


def client_certificate(directory, name, ca, serial):
    """Ephemeral leaf scoped to clientAuth; private keys never logged."""
    subprocess.run(["openssl", "req", "-new", "-newkey", "ec",
                    "-pkeyopt", "ec_paramgen_curve:prime256v1", "-nodes",
                    "-keyout", name+".key", "-out", name+".csr",
                    "-subj", "/CN="+name], cwd=directory, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    ext = directory/"client.ext"
    ext.write_text("basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature\nextendedKeyUsage=clientAuth\n")
    subprocess.run(["openssl", "x509", "-req", "-in", name+".csr",
                    "-CA", ca+".pem", "-CAkey", ca+".key", "-set_serial", str(serial),
                    "-days", "1", "-extfile", str(ext), "-out", name+".pem"],
                   cwd=directory, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)


class Gateway:
    """Single accepted connection, no second active owner or retry.

    Serial accept, fixed intake/response bounds, absolute request deadline,
    ephemeral 127.0.0.1 only. Caller owns and closes the listener. A later
    pipelined request can never be dispatched; buffered trailing bytes reject
    the first envelope. No generic HTTP parsing or unauthenticated fallback.
    """
    def __init__(self, owner, directory):
        self.owner = owner
        self.ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        self.ctx.minimum_version = ssl.TLSVersion.TLSv1_2
        self.ctx.load_cert_chain(directory/"valid.pem", directory/"valid.key")
        self.ctx.load_verify_locations(cafile=directory/"root.pem")
        self.ctx.verify_mode = ssl.CERT_REQUIRED
        self.pin = hashlib.sha256(ssl.PEM_cert_to_DER_cert(
            (directory/"reader.pem").read_text())).digest()

    def serve(self, listener, state, allocation_failure=False, expiry_fault=None):
        try:
            conn, peer = listener.accept()
            # One absolute deadline from socket acceptance, including TLS,
            # frame intake, SDK owner handoff and public response. Never
            # grant a new time budget after a slow handshake or owner turn.
            budget = ConnectionBudget()
            state["accepted_deadline"] = budget.deadline
            with conn:
                state["accepted"].set()
                assert peer[0] == "127.0.0.1"
                def set_budget(sock):
                    remaining = budget.remaining_seconds()
                    if remaining <= 0:
                        return False
                    sock.settimeout(remaining)
                    return True
                def send_within(sock, value):
                    # Bounded positive writes only; each chunk uses the
                    # original deadline. Already accepted TLS bytes cannot
                    # be retracted. A truncated response is terminal and
                    # never retried or treated as a complete delivery.
                    state["response_size"] = len(value)
                    while state["written"] < len(value):
                        if not set_budget(sock):
                            return False
                        offset = state["written"]
                        part = sock.send(value[offset:offset+RESPONSE_CHUNK])
                        if part <= 0:
                            return False
                        state["written"] += part
                        state["writes"] += 1
                        if expiry_fault == "partial_response":
                            budget.fault(budget.deadline)
                        if budget.remaining_seconds() <= 0:
                            return False
                    return True
                def inject_expiry(stage):
                    # Test-only scheduled boundary fault; never an SDK
                    # latency or physical performance measurement.
                    if expiry_fault == stage:
                        time.sleep(budget.remaining_seconds() + 0.005)
                if not set_budget(conn):
                    return
                with self.ctx.wrap_socket(conn, server_side=True) as secured:
                    state["tls"] = True
                    if expiry_fault == "handshake_budget":
                        budget.fault(budget.deadline)
                    elif expiry_fault == "missing_gateway_clock":
                        budget.fault(None)
                    elif expiry_fault == "rollback_gateway_clock":
                        budget.fault(budget.last-1)
                    if not set_budget(secured):
                        return
                    if not secrets.compare_digest(hashlib.sha256(
                            secured.getpeercert(binary_form=True)).digest(), self.pin):
                        send_within(secured, http(403))
                        return
                    try:
                        # Test-only fault at the unique bounded intake
                        # allocation boundary, before any SDK handoff.
                        if allocation_failure:
                            raise MemoryError
                        wire = bytearray()
                    except MemoryError:
                        send_within(secured, http(503))
                        return
                    while len(wire) <= LIMIT:
                        if not set_budget(secured):
                            return
                        part = secured.recv(LIMIT-len(wire)+1)
                        if not part:
                            return
                        wire.extend(part)
                        if len(wire) > LIMIT:
                            break
                        if b"\r\n\r\n" in wire:
                            while secured.pending() and len(wire) <= LIMIT:
                                if not set_budget(secured):
                                    return
                                wire.extend(secured.recv(LIMIT-len(wire)+1))
                            break
                    if len(wire) > LIMIT:
                        send_within(secured, http(413))
                        return
                    # The parser refuses extra bytes, bodies, version/host
                    # mismatches, and unsupported or stale requests.
                    inject_expiry("before_handoff")
                    if not set_budget(secured):
                        return
                    state["handoff"] += 1
                    state["forwarded_deadline"] = budget.deadline
                    try:
                        response = self.owner.request(bytes(wire), deadline_us=budget.deadline)
                    except OSError as exc:
                        raise RuntimeError("private SDK API handoff failed") from exc
                    # Settle the serialized owner's private response, but
                    # never publish it after the original deadline expired.
                    inject_expiry("after_owner")
                    if not send_within(secured, response):
                        return
                    state["sent"] = True
                    try:
                        if set_budget(secured):
                            secured.unwrap().close()
                    except (OSError, ssl.SSLError):
                        pass
        except (OSError, ssl.SSLError) as exc:
            # No retry, no credential error details, no response on failed
            # handshake, incomplete receive, cancellation or teardown.
            if not state["tls"] and isinstance(exc, TimeoutError):
                state["handshake_timeout"] = True
        except BaseException as exc:
            state["error"] = exc
        finally:
            state["retired"] = True


@contextlib.contextmanager
def active(gateway, allocation_failure=False, expiry_fault=None):
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(3)
        state = dict(accepted=threading.Event(), tls=False, handoff=0, sent=False,
                     accepted_deadline=None, forwarded_deadline=None, written=0,
                     writes=0, response_size=0, handshake_timeout=False, retired=False)
        thread = threading.Thread(target=gateway.serve,
                                  args=(listener, state, allocation_failure, expiry_fault))
        thread.start()
        try:
            yield listener.getsockname()[1], state
        finally:
            thread.join(5)
            assert not thread.is_alive() and state["retired"], "gateway worker not retired"
            if "error" in state:
                raise state["error"]


def client(directory, port, wire, credential="reader", ca="root", name="thermion.test"):
    context = ssl.create_default_context(cafile=directory/(ca+".pem"))
    context.minimum_version = ssl.TLSVersion.TLSv1_2
    if credential:
        context.load_cert_chain(directory/(credential+".pem"), directory/(credential+".key"))
    data = bytearray()
    try:
        with socket.create_connection(("127.0.0.1", port), timeout=3) as conn:
            with context.wrap_socket(conn, server_hostname=name) as secured:
                if wire:
                    secured.sendall(wire)
                while True:
                    chunk = secured.recv(2048-len(data)+1)
                    if not chunk:
                        break
                    data.extend(chunk)
                    assert len(data) <= 2048
                try:
                    secured.unwrap().close()
                except (OSError, ssl.SSLError):
                    pass
    except (ssl.SSLError, ConnectionResetError, BrokenPipeError):
        pass
    return bytes(data)


def decoded(data, expected, head_only=False):
    head, _, body = data.partition(b"\r\n\r\n")
    assert _ and head.startswith(f"HTTP/1.1 {expected} ".encode())
    headers = dict(line.split(b": ", 1) for line in head.split(b"\r\n")[1:])
    assert headers[b"Cache-Control"] == b"no-store" and headers[b"Connection"] == b"close"
    length = int(headers[b"Content-Length"])
    if expected == 200:
        assert length > 0 and ((not body) if head_only else len(body) == length)
    else:
        assert not body and length == 0
    return length, json.loads(body) if body else None


def verify(binary, directory):
    for name, ca, serial in (("reader", "root", 101), ("other-reader", "root", 102),
                             ("foreign-reader", "other", 103)):
        client_certificate(directory, name, ca, serial)
    checks = 0

    def check(condition, label):
        nonlocal checks
        assert condition, label
        checks += 1
        print("THERMION_PRODUCT_API_CASE "+label+" PASS")

    with root_owner(binary) as owner:
        gateway = Gateway(owner, directory)

        def exchange(wire, code, label, attempts=1, dispatched=0, **options):
            before = owner.counts()
            with active(gateway, options.pop("allocation_failure", False)) as (port, state):
                data = client(directory, port, wire, **options)
            result = decoded(data, code, head_only=wire.startswith(b"HEAD ")) if code else (0, None)
            check((code != 0 or not data) and state["handoff"] == attempts and
                  state["retired"] and
                  (state["forwarded_deadline"] == state["accepted_deadline"] if attempts
                   else state["forwarded_deadline"] is None) and
                  tuple(a-b for a,b in zip(owner.counts(),before)) ==
                  (attempts, dispatched, dispatched, dispatched, dispatched), label)
            return result

        cap_len, cap = exchange(b"GET"+CAP, 200, "capability_get", dispatched=1)
        check(cap == {"schema": 1, "scope": "isolated_sdk_linux",
                      "boot": {"fixture_id": owner.boot, "sequence": 1},
                      "config": {"generation": None, "state": "unavailable"},
                      "capabilities": {"status": "read_only", "methods": ["GET", "HEAD"],
                                       "product_listener": False, "mutation": False,
                                       "physical_acceptance": False}}, "capability_schema")
        check(exchange(b"HEAD"+CAP, 200, "capability_head", dispatched=1) ==
              (cap_len, None), "capability_head_parity")
        status_len, status = exchange(status_wire(owner.boot), 200, "status_get", dispatched=1)
        check(status["boot"] == cap["boot"] and status["config"] == cap["config"] and
              status["schema"] == 1 and status["scope"] == cap["scope"] and
              status["status"] == {"schema": 1, "scope": "selected_local_fixture",
                 "logical_stop": "asserted_mock", "board": "unqualified",
                 "sensor": "unavailable", "temperature": None, "heater": "unobserved",
                 "fan": "unobserved", "wifi": "unconfigured", "display": "disabled",
                 "api": "unavailable", "printer": "unconfigured", "transport": "unavailable",
                 "physical_acceptance": "not_verified", "thermal": "mock_denial_observed",
                 "preview": "static_only"}, "actual_owner_status_identity")
        check(exchange(status_wire(owner.boot, b"HEAD"), 200, "status_head", dispatched=1) ==
              (status_len, None), "status_head_parity")
        for wire, code, label in (
            (status_wire("0"*32 if owner.boot != "0"*32 else "1"*32), 412, "stale_boot"),
            (status_wire(owner.boot).replace(b"config-unavailable", b"config-1"), 400, "unavailable_config_mismatch"),
            (b"GET"+CAP.replace(b"v1", b"v2"), 400, "unknown_version"),
            (b"GET"+CAP.replace(b"thermion.local", b"other.local"), 400, "invalid_host"),
            (b"POST"+CAP, 405, "mutation_refused"),
            (b"GET"+CAP[:-2]+b"Authorization: Bearer synthetic\r\n\r\n", 400, "unknown_header"),
            (b"GET"+CAP+b"body", 400, "body_refused"),
            (b"GET"+CAP+b"GET"+CAP, 400, "buffered_pipeline_refused"),
            (b"GET"+CAP.replace(b"/capabilities ", b"/capabilities?query=1 "), 400, "query_refused"),
            (b"GET "+b"x"*(LIMIT+1), 413, "oversized_intake"),
        ):
            exchange(wire, code, label, attempts=0 if code == 413 else 1)
        # Defense in depth even on the private test channel.
        before = owner.dispatches
        decoded(owner.request(b"GET"+CAP, admitted=False), 403)
        decoded(owner.request(b"x"*(LIMIT+1)), 413)
        check(owner.dispatches == before, "private_scope_and_bound")
        # Exact SDK owner admission: invalid, elapsed and overly extended
        # deadlines cannot post a local read, even via its private pipe.
        for deadline, label in ((0, "zero_deadline_refused"),
                                (monotonic_us()-1, "expired_deadline_refused"),
                                (monotonic_us()+2*DEADLINE_US, "extended_deadline_refused")):
            before = owner.attempts, owner.dispatches
            decoded(owner.request(b"GET"+CAP, deadline_us=deadline), 503)
            check((owner.attempts, owner.dispatches) == (before[0]+1, before[1]), label)
        # Real mutual TLS and SDK owner, with test-only boundary delay.
        # Expiry before handoff forbids dispatch; expiry after an actual
        # completed read discards the response rather than renewing time.
        for stage, count in (("before_handoff", 0), ("after_owner", 1)):
            before = owner.attempts, owner.dispatches
            with active(gateway, expiry_fault=stage) as (port, state):
                data = client(directory, port, b"GET"+CAP)
            check(not data and state["tls"] and not state["sent"] and
                  state["handoff"] == count and
                  (owner.attempts-before[0], owner.dispatches-before[1]) == (count, count),
                  "deadline_"+stage)

        exchange(b"", 403, "valid_ca_wrong_scope", attempts=0, credential="other-reader")
        exchange(b"GET"+CAP, 0, "no_client_certificate", attempts=0, credential=None)
        exchange(b"GET"+CAP, 0, "foreign_client_ca", attempts=0, credential="foreign-reader")
        exchange(b"GET"+CAP, 0, "wrong_server_ca", attempts=0, ca="other")
        exchange(b"GET"+CAP, 0, "wrong_server_name", attempts=0, name="wrong.test")
        exchange(b"", 503, "allocation_failure", attempts=0, allocation_failure=True)
        # First connection stalls before TLS; another may be queued by the
        # kernel but cannot reach the unique active owner. Closing both
        # retires the listener without an SDK dispatch.
        start = owner.attempts
        with active(gateway) as (port, state):
            with socket.create_connection(("127.0.0.1", port), timeout=2):
                assert state["accepted"].wait(2)
                with socket.create_connection(("127.0.0.1", port), timeout=2):
                    assert owner.attempts == start
        check(state["handoff"] == 0 and not state["tls"] and owner.attempts == start,
              "cancel_and_backlog_no_dispatch")
        exchange(b"GET incomplete", 0, "partial_deadline", attempts=0)
        # A plaintext peer cannot reach the authenticated service.
        with active(gateway) as (port, state):
            with socket.create_connection(("127.0.0.1", port), timeout=2) as conn:
                conn.sendall(b"GET"+CAP)
                conn.shutdown(socket.SHUT_WR)
                try:
                    data = conn.recv(1024)
                except ConnectionResetError:
                    data = b""
        check(not data.startswith(b"HTTP/") and not state["tls"] and
              state["handoff"] == 0, "plaintext_refused")
        owner.stale()
        _, after = exchange(status_wire(owner.boot), 200, "status_after_local_mock_stop", dispatched=1)
        check(after["status"]["thermal"] == "stale" and after["status"]["preview"] == "unavailable" and
              after["boot"] == status["boot"] and after["config"] == status["config"] and
              after["status"]["temperature"] is None, "stale_status_truthful")
        previous_boot = owner.boot
    with root_owner(binary, cancel=True) as new:
        check(new.boot != previous_boot, "fresh_boot_identity")
        gateway = Gateway(new, directory)
        with active(gateway) as (port, state):
            data = client(directory, port, status_wire(previous_boot))
        decoded(data, 412)
        check(state["handoff"] == 1 and new.attempts == 1 and new.dispatches == 0,
              "previous_boot_rejected_after_restart")
    def boundary(condition, label, owner, before, state):
        check(condition, label)
        counts = dict(zip(("attempted", "posted", "sink_calls", "replay_refused", "successful"),
                          (a-b for a,b in zip(owner.counts(),before))))
        counts.update(tls=state["tls"], handoff=state["handoff"], written=state["written"],
                      writes=state["writes"], response_size=state["response_size"],
                      complete=state["sent"], retired=state["retired"],
                      handshake_timeout=state["handshake_timeout"],
                      owner_fault=owner.last_turn["fault"] if state["handoff"] else 0,
                      owner_inhibited=owner.last_turn["inhibited"] if state["handoff"] else None,
                      deadline_forwarded=(state["forwarded_deadline"] == state["accepted_deadline"]
                                          if state["handoff"] else False))
        print("THERMION_PRODUCT_API_BOUNDARY "+label+" "+
              json.dumps(counts, separators=(",",":"), sort_keys=True))

    # Each new fault uses a fresh real SDK process or one retired gateway.
    # Fault-injected ticks are boundary witnesses, not measured latency.
    with root_owner(binary) as owner:
        gateway = Gateway(owner, directory)
        before = owner.counts()
        with active(gateway) as (port, state):
            # Withhold TLS bytes until the actual server handshake times out.
            # No timing threshold asserted against a shared runner's wall clock.
            with socket.create_connection(("127.0.0.1", port), timeout=5) as conn:
                assert state["accepted"].wait(3)
                try:
                    data = conn.recv(1)
                except ConnectionResetError:
                    data = b""
        boundary(not data and state["handshake_timeout"] and state["retired"] and
              not state["tls"] and state["handoff"] == state["written"] == 0 and
              state["forwarded_deadline"] is None and owner.counts() == before,
              "handshake_timeout_no_handoff",owner,before,state)
        for fault, label in (
            ("handshake_budget", "handshake_budget_exhausted_after_tls"),
            ("missing_gateway_clock", "gateway_missing_clock_refused"),
            ("rollback_gateway_clock", "gateway_rollback_clock_refused"),
        ):
            before = owner.counts()
            with active(gateway, expiry_fault=fault) as (port, state):
                data = client(directory, port, b"GET"+CAP)
            boundary(not data and state["tls"] and state["retired"] and not state["sent"] and
                  state["handoff"] == state["written"] == 0 and
                  state["forwarded_deadline"] is None and owner.counts() == before,
                  label,owner,before,state)
        before = owner.counts()
        with active(gateway, expiry_fault="partial_response") as (port, state):
            data = client(directory, port, b"GET"+CAP)
        try:
            decoded(data, 200)
        except AssertionError:
            incomplete_refused = True
        else:
            incomplete_refused = False
        boundary(incomplete_refused and state["tls"] and state["retired"] and not state["sent"] and
              state["handoff"] == 1 and state["writes"] == 1 and
              0 < state["written"] <= RESPONSE_CHUNK < state["response_size"] and
              len(data) == state["written"] and
              data.startswith(b"HTTP/1.1 200 OK\r\n") and
              b"\r\n\r\n" not in data and
              state["forwarded_deadline"] == state["accepted_deadline"] and
              tuple(a-b for a,b in zip(owner.counts(),before)) == (1,1,1,1,1),
              "partial_response_retired_no_retry",owner,before,state)
        before = owner.counts()
        with active(gateway) as (port, state):
            data = client(directory, port, b"GET"+CAP)
        _, fresh = decoded(data, 200)
        boundary(fresh["boot"]["fixture_id"] == owner.boot and state["sent"] and
              state["retired"] and state["handoff"] == 1 and
              state["written"] == state["response_size"] == len(data) and
              state["forwarded_deadline"] == state["accepted_deadline"] and
              tuple(a-b for a,b in zip(owner.counts(),before)) == (1,1,1,1,1),
              "fresh_connection_after_partial_only_one_read",owner,before,state)
    for fault, posted, label in (
        ("missing_admission", 0, "owner_missing_clock_no_post"),
        ("rollback_before_post", 0, "owner_rollback_clock_no_post"),
        ("expired_sink_start", 1, "owner_expired_sink_start_retired"),
        ("expired_sink_end", 1, "owner_expired_sink_end_retired"),
        ("missing_before_reply", 1, "owner_missing_clock_before_reply_retired"),
    ):
        with root_owner(binary, fault=fault) as owner:
            before = owner.counts()
            gateway = Gateway(owner, directory)
            with active(gateway) as (port, state):
                data = client(directory, port, b"GET"+CAP)
            decoded(data, 503)
            boundary(state["tls"] and state["retired"] and state["sent"] and
                  state["handoff"] == 1 and
                  state["forwarded_deadline"] == state["accepted_deadline"] and
                  owner.counts() == (1,posted,posted,posted,0) and
                  owner.last_turn == dict(posted=posted, sink_calls=posted,
                                          replay_refused=posted, fault=1, inhibited=1),
                  label,owner,before,state)
    print(f"THERMION_PRODUCT_API_LOOPBACK {checks}/{checks} PASS")
    # The fixed total prevents accidentally skipping a named witness.
    assert checks == 48, checks
