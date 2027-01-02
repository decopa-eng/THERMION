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
CAP = b" /api/v1/capabilities HTTP/1.1\r\nHost: thermion.local\r\n\r\n"
REASONS = {200: "OK", 400: "Bad Request", 403: "Forbidden",
           405: "Method Not Allowed", 412: "Precondition Failed",
           413: "Content Too Large", 503: "Service Unavailable"}


def monotonic_us():
    # Shared Linux CLOCK_MONOTONIC, same epoch and units as the SDK fixture.
    return time.monotonic_ns() // 1000


def remaining_seconds(deadline_us):
    return max(0, deadline_us - monotonic_us()) / 1_000_000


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
    def __init__(self, binary):
        self.boot = secrets.token_hex(16)
        self.buffer = bytearray()
        self.attempts = self.dispatches = 0
        self.proc = subprocess.Popen([str(binary)], stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, bufsize=0,
                                     env=dict(os.environ, THM_TLS_CASE="product_api",
                                              THM_PRODUCT_API_BOOT=self.boot))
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
        code, size, encoded = self.line("THERMION_PRODUCT_API_REPLY ").split(" ")
        code, size = int(code), int(size)
        body = b"" if encoded == "-" else bytes.fromhex(encoded)
        assert code in REASONS and 0 <= size <= 895
        assert (len(body) == size if body else
                code != 200 or wire.startswith(b"HEAD "))
        assert (code == 200 or (size == 0 and not body))
        self.attempts += 1
        self.dispatches += code == 200
        return http(code, size, body)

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
                          "retired=1 inhibited=1")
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
def root_owner(binary, cancel=False):
    owner = Root(binary)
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
            deadline = monotonic_us() + DEADLINE_US
            with conn:
                state["accepted"].set()
                assert peer[0] == "127.0.0.1"
                def set_budget(sock):
                    remaining = remaining_seconds(deadline)
                    if remaining <= 0:
                        return False
                    sock.settimeout(remaining)
                    return True
                def send_within(sock, value):
                    if not set_budget(sock):
                        return False
                    sock.sendall(value)
                    return True
                def inject_expiry(stage):
                    # Test-only scheduled boundary fault; never an SDK
                    # latency or physical performance measurement.
                    if expiry_fault == stage:
                        time.sleep(remaining_seconds(deadline) + 0.005)
                if not set_budget(conn):
                    return
                with self.ctx.wrap_socket(conn, server_side=True) as secured:
                    state["tls"] = True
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
                    try:
                        response = self.owner.request(bytes(wire), deadline_us=deadline)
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
        except (OSError, ssl.SSLError):
            # No retry, no credential error details, no response on failed
            # handshake, incomplete receive, cancellation or teardown.
            pass
        except BaseException as exc:
            state["error"] = exc


@contextlib.contextmanager
def active(gateway, allocation_failure=False, expiry_fault=None):
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(3)
        state = dict(accepted=threading.Event(), tls=False, handoff=0, sent=False)
        thread = threading.Thread(target=gateway.serve,
                                  args=(listener, state, allocation_failure, expiry_fault))
        thread.start()
        try:
            yield listener.getsockname()[1], state
        finally:
            thread.join(5)
            assert not thread.is_alive(), "gateway worker not retired"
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


def decoded(data, expected):
    head, _, body = data.partition(b"\r\n\r\n")
    assert _ and head.startswith(f"HTTP/1.1 {expected} ".encode())
    headers = dict(line.split(b": ", 1) for line in head.split(b"\r\n")[1:])
    assert headers[b"Cache-Control"] == b"no-store" and headers[b"Connection"] == b"close"
    length = int(headers[b"Content-Length"])
    assert not body or len(body) == length
    assert expected == 200 or (not body and length == 0)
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
            before = owner.attempts, owner.dispatches
            with active(gateway, options.pop("allocation_failure", False)) as (port, state):
                data = client(directory, port, wire, **options)
            result = decoded(data, code) if code else (0, None)
            check((code != 0 or not data) and state["handoff"] == attempts and
                  (owner.attempts-before[0], owner.dispatches-before[1]) ==
                  (attempts, dispatched), label)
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
    print(f"THERMION_PRODUCT_API_LOOPBACK {checks}/{checks} PASS")
    # The fixed total prevents accidentally skipping a named witness.
    assert checks == 37, checks
