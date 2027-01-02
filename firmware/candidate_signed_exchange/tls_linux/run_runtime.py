"""Independent Python/OpenSSL loopback server; generated ephemeral test PKI only."""
import datetime as dt
import json
import os
import pathlib
import re
import socket
import shutil
import ssl
import subprocess
import sys
import tempfile
import threading
from product_api_loopback import verify as product_api_verify

def run(*args, cwd):
    subprocess.run(args, cwd=cwd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)

def root(directory, name):
    run("openssl", "req", "-new", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1",
        "-nodes", "-keyout", name+".key", "-out", name+".pem", "-days", "2",
        "-subj", "/CN="+name, "-addext", "basicConstraints=critical,CA:TRUE",
        "-addext", "keyUsage=critical,keyCertSign,cRLSign", cwd=directory)
    run("openssl", "x509", "-in", name+".pem", "-outform", "DER", "-out", name+".der", cwd=directory)

def issue(directory, name, start, end):
    run("openssl", "req", "-new", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1",
        "-nodes", "-keyout", name+".key", "-out", name+".csr", "-subj", "/CN=thermion.test", cwd=directory)
    fmt = "%Y%m%d%H%M%SZ"
    run("openssl", "ca", "-batch", "-notext", "-config", "ca.conf", "-in", name+".csr",
        "-out", name+".pem", "-startdate", start.strftime(fmt), "-enddate", end.strftime(fmt), cwd=directory)

def execute(binary, directory, mode, publish=True):
    cert = "expired" if mode == "expired" else "valid"
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ctx.maximum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(directory/(cert+".pem"), directory/(cert+".key"))
    query_mode = mode in ("query", "abrupt", "trailing", "moon", "revoked")
    address = socket.gethostbyname(socket.gethostname()) if mode in ("moon","revoked") else "127.0.0.1"
    state = {"accepted": False, "handshake": False, "data": False, "exact": False, "sent": False}
    with socket.socket() as listener:
        listener.bind((address, 0))
        listener.listen(1)
        listener.settimeout(4)
        expected_connections = 5 if mode=="moon" else 1
        completed = []
        def server_one(index):
            try:
                conn, peer = listener.accept()
                state["accepted"] = peer[0] == address
                with conn:
                    conn.settimeout(3)
                    with ctx.wrap_socket(conn, server_side=True) as secured:
                        state["handshake"] = True
                        if not query_mode:
                            state["data"] = bool(secured.recv(1))
                        else:
                            data = b""
                            while len(data) <= 224 and not data.endswith(b"\r\n\r\n"):
                                part = secured.recv(224-len(data)+1)
                                if not part:
                                    break
                                data += part
                            path = (b"/printer/objects/query?webhooks=state&print_stats=state&virtual_sdcard=progress"
                                    if mode in ("trailing","moon","revoked") else b"/api/v1/status")
                            expected = (b"GET "+path+b" HTTP/1.1\r\nHost: thermion.test:"+
                                        str(listener.getsockname()[1]).encode()+
                                        b"\r\nAccept: application/json\r\nConnection: close\r\n\r\n")
                            state["exact"] = data == expected
                            if not state["exact"]:
                                return
                            body = (b'{"result":{"eventtime":1,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.5}}}}'
                                    if mode in ("moon","revoked") else b'{"printer":{"state":"PRINTING"},"job":{"progress":50}}')
                            if mode=="moon" and index==1:
                                body=body.replace(b'"eventtime":1',b'"eventtime":2').replace(b'"progress":0.5',b'"progress":0.75')
                            if mode=="moon" and index==2:
                                body=body.replace(b'"eventtime":1',b'"eventtime":3').replace(b'"progress":0.5',b'"progress":0.9')
                            response = (b"HTTP/1.1 200 OK\r\nContent-Length: "+str(len(body)).encode()+
                                        b"\r\nContent-Type: application/json\r\n\r\n"+body)
                            if mode=="trailing":
                                response += b"x"
                            secured.sendall(response[:23])
                            secured.sendall(response[23:])
                            state["sent"] = True
                            if mode=="abrupt":
                                # Close transport without an authenticated TLS alert.
                                os.close(secured.detach())
                            else:
                                with secured.unwrap():
                                    pass
            except (OSError, ssl.SSLError):
                pass
        def server():
            for index in range(expected_connections):
                for key in state:
                    state[key]=False
                server_one(index)
                if not state["accepted"] or state["data"]:
                    return
                if (mode=="valid" or query_mode) and not state["handshake"]:
                    return
                if query_mode and not (state["exact"] and state["sent"]):
                    return
                completed.append(index)
        thread = threading.Thread(target=server)
        thread.start()
        try:
            env = dict(os.environ, THM_TLS_CA=str(directory/("other.der" if mode=="ca" else "root.der")),
                       THM_TLS_PORT=str(listener.getsockname()[1]), THM_TLS_CASE=mode, THM_TLS_LAN_IP=address)
            proc = subprocess.run([str(binary)], env=env, timeout=8, capture_output=True, text=True)
            if publish:
                print(proc.stdout, end="")
                print(proc.stderr, end="", file=sys.stderr)
            else:
                for line in proc.stdout.splitlines():
                    print("THERMION_MOON_REPEAT "+line)
                for line in proc.stderr.splitlines():
                    print("THERMION_MOON_REPEAT "+line, file=sys.stderr)
            if proc.returncode or "THERMION_TLS_RUNTIME_CASE "+mode+" flags=" not in proc.stdout:
                raise RuntimeError("client failed: "+mode)
            if mode in ("query","moon") and ("THERMION_TLS_RECOVERY_ROOT_RETIRED PASS" not in proc.stdout or
                                               "THERMION_TLS_NETWORK_OWNER_TURN PASS" not in proc.stdout or
                                               "THERMION_TLS_NETWORK_CLEANUP_DEADLINE PASS" not in proc.stdout or
                                               "THERMION_TLS_NETWORK_SCHEDULED_LOOP PASS" not in proc.stdout or
                                               "THERMION_TLS_OWNER_PRESENTATION PASS" not in proc.stdout or
                                               "THERMION_TLS_ROOT_NAME_PREFLIGHT PASS" not in proc.stdout):
                raise RuntimeError("missing recovery, TLS name preflight or network owner turn evidence")
            if mode=="moon" and ("THERMION_TLS_NETWORK_WAKE_HINT PASS" not in proc.stdout or
                                 "THERMION_TLS_REPEATED_STATUS PASS" not in proc.stdout or
                                 "THERMION_TLS_APPROVED_SESSION_RESTART PASS" not in proc.stdout or
                                 "THERMION_TLS_WAITING_GATE_LOSS PASS" not in proc.stdout or
                                 "THERMION_TLS_COMPLETED_GATE_LOSS PASS" not in proc.stdout or
                                 "THERMION_TLS_PERIODIC_COMPLETION_REFUSAL 2/2 PASS" not in proc.stdout):
                raise RuntimeError("missing periodic root lifecycle evidence")
            if mode=="moon":
                presentation = re.findall(
                    r"^THERMION_SYNTHETIC_PRINTER_ADVISORY scope=fixture_only provider=moonraker fixture_model_id=11 fixture_firmware_id=22 activity=printing progress_permille=500 activity_age_us=(\d+) progress_age_us=(\d+) chamber=unsupported$",
                    proc.stdout, re.MULTILINE)
                if len(presentation)!=1 or any(int(age)>1000000 for age in presentation[0]):
                    raise RuntimeError("missing or invalid fixture-only printer presentation")
                if "THERMION_SYNTHETIC_PRINTER_ADVISORY_LOSS identity=unavailable activity=unavailable progress=unavailable PASS" not in proc.stdout.splitlines():
                    raise RuntimeError("printer presentation did not clear on loss")
            if mode in ("moon","revoked"):
                expected_marker = ("THERMION_TLS_NVS_ROOT_ADVISORY PASS" if mode=="moon"
                                   else "THERMION_TLS_NVS_POST_RESPONSE_REVOKE PASS")
                for marker in ("THERMION_TLS_NVS_PROFILE_REOPEN PASS",
                               "THERMION_TLS_NVS_DISABLED_REOPEN PASS", expected_marker):
                    if marker not in proc.stdout:
                        raise RuntimeError("missing SDK NVS evidence: "+marker)
        finally:
            thread.join(5)
        if thread.is_alive() or len(completed)!=expected_connections or not state["accepted"] or state["data"]:
            raise RuntimeError("server evidence failed: "+mode)
        if (mode=="valid" or query_mode) and not state["handshake"]:
            raise RuntimeError("server did not confirm TLS handshake")
        if query_mode and not (state["exact"] and state["sent"]):
            raise RuntimeError("server query/response evidence failed: "+mode)

def main():
    binary=pathlib.Path(sys.argv[1]).resolve(strict=True)
    # Private emulated partition, no radio or device I/O; preserve exact SDK bytes.
    with tempfile.TemporaryDirectory(prefix="thermion-wifi-") as work:
        shutil.copyfile(binary.parent/"partition_table"/"partition-table.bin", pathlib.Path(work)/"partition-table.bin")
        wifi=subprocess.run([str(binary)],cwd=work,env=dict(os.environ,THM_TLS_CASE="product_wifi"),
                            timeout=25,capture_output=True,text=True)
        print(wifi.stdout,end="")
        print(wifi.stderr,end="",file=sys.stderr)
        states=[json.loads(line.removeprefix("THERMION_PRODUCT_WIFI_STATE ")) for line in wifi.stdout.splitlines()
                if line.startswith("THERMION_PRODUCT_WIFI_STATE ")]
        expected=["missing_profile", "first_run", "invalid_input", "testing", "associated", "ip_ready", "profile_confirmed", "connection_lost", "old_session_refused", "reconnect_pending", "stale_generation_refused", "reconnect_associated", "reconnect_ip_pending", "restored", "canceled", "canceled_replay_refused", "foreign_event_refused", "loss_before_association", "loss_after_association", "duplicate_ip_refused", "persist_failed_before", "persist_uncertain_after", "restart_after_uncertainty", "persist_link_lost_after_commit", "restart_after_link_loss_commit"]
        if (wifi.returncode or [item["state"] for item in states]!=expected or
                "THERMION_PRODUCT_WIFI_JOURNEY 25/25 PASS" not in wifi.stdout.splitlines()):
            raise RuntimeError("SDK Wi-Fi owner journey failed")
    # Original selected provider owners and actual receipt-age expiry; all
    # inputs are locally generated complete MQTT/HTTP frames, not peers.
    printer=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="product_printer"),
                           timeout=25,capture_output=True,text=True)
    print(printer.stdout,end="")
    print(printer.stderr,end="",file=sys.stderr)
    printer_states=[json.loads(line.removeprefix("THERMION_PRODUCT_PRINTER_STATE ")) for line in printer.stdout.splitlines()
                    if line.startswith("THERMION_PRODUCT_PRINTER_STATE ")]
    journeys=["waiting","current","duplicate_refused","missing","stale","recovered","ambiguous_activity","inactive_progress","paused_report","reordered_refused","network_lost",
              "late_refused","restarted","invalid_frame"]
    expected=[(None,"unselected")]+[(p,s) for p in ("bambu","klipper","prusa","snapmaker") for s in journeys]
    if (printer.returncode or [(x["provider"],x["state"]) for x in printer_states]!=expected or
            "THERMION_BOARD_SENSOR_EVIDENCE 33/33 PASS" not in printer.stdout.splitlines() or
            "THERMION_PRODUCT_PRINTER_JOURNEY 57/57 PASS" not in printer.stdout.splitlines()):
        raise RuntimeError("SDK printer advisory journey failed")
    # Real existing bounded MockDiagnostics owner inside isolated SDK Linux;
    # resource values are explicitly generated structure fixtures, no hardware metrics.
    diag=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="product_diagnostics"),
                        timeout=12,capture_output=True,text=True)
    print(diag.stdout,end="")
    print(diag.stderr,end="",file=sys.stderr)
    diagnostics=[json.loads(x.removeprefix("THERMION_PRODUCT_DIAGNOSTICS_STATE ")) for x in diag.stdout.splitlines()
                 if x.startswith("THERMION_PRODUCT_DIAGNOSTICS_STATE ")]
    expected_diag=["unavailable","current","overflow","rejected","stale","invalid","resource_invalid","resource_stale","clock_loss","restart","ambiguous_reset","foreign_reset","expired_reset"]
    if (diag.returncode or [x["case"] for x in diagnostics]!=expected_diag or
            any(x["device_measured"] or x["cpu"]!="unavailable" or x["rf"]!="unavailable" for x in diagnostics) or
            "THERMION_PRODUCT_DIAGNOSTICS_JOURNEY 10/10 PASS" not in diag.stdout.splitlines() or
            diag.stdout.splitlines().count("THERMION_DIAGNOSTICS_RESET_HYGIENE 3/3 PASS")!=1):
        raise RuntimeError("SDK diagnostics owner journey failed")
    # Actual existing update request/config/lease/boot observation owners,
    # exclusively injected software evidence; never device or flash.
    maintenance=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="product_maintenance"),
                               timeout=12,capture_output=True,text=True)
    print(maintenance.stdout,end="")
    print(maintenance.stderr,end="",file=sys.stderr)
    maintenance_states=[json.loads(x.removeprefix("THERMION_PRODUCT_MAINTENANCE_STATE ")) for x in maintenance.stdout.splitlines()
                        if x.startswith("THERMION_PRODUCT_MAINTENANCE_STATE ")]
    expected_maintenance=["unavailable","corrupt","incompatible","unauthorized","verified_transfer","duplicate","interrupted","drained","lease_released","wrong_selection","selected","boot_mismatch","running_pending","confirmed","clock_lost","running_rejected","rolled_back"]
    if (maintenance.returncode or [x["case"] for x in maintenance_states]!=expected_maintenance or
            any(x["write_authorized"] or x["installed_image"] is not None or x["secure_boot"]!="unverified" for x in maintenance_states) or
            "THERMION_PRODUCT_MAINTENANCE_JOURNEY 17/17 PASS" not in maintenance.stdout.splitlines()):
        raise RuntimeError("SDK maintenance owner journey failed")
    # Actual local response and canonical EOF-framed request/one-shot ownership.
    web=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="preview_loopback"),
                       timeout=12,capture_output=True,text=True)
    print(web.stdout,end="")
    print(web.stderr,end="",file=sys.stderr)
    if (web.returncode or "THERMION_SDK_WEB_LOOPBACK 80/80 PASS" not in web.stdout.splitlines()
            or "THERMION_SDK_WEB_TCP_WORKER 23/23" not in web.stdout.splitlines()):
        raise RuntimeError("selected loopback web preview failed")
    worker=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="worker_task"),
                          timeout=12,capture_output=True,text=True)
    print(worker.stdout,end="")
    print(worker.stderr,end="",file=sys.stderr)
    if worker.returncode or "THERMION_SDK_WEB_TASK 14/14" not in worker.stdout.splitlines():
        raise RuntimeError("actual isolated SDK worker task qualification failed")
    worker_deadline=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="worker_deadline"),
                                   timeout=12,capture_output=True,text=True)
    print(worker_deadline.stdout,end="")
    print(worker_deadline.stderr,end="",file=sys.stderr)
    if worker_deadline.returncode or "THERMION_SDK_WEB_DEADLINE 14/14" not in worker_deadline.stdout.splitlines():
        raise RuntimeError("autonomous worker deadline retirement failed")
    for launch_mode in ("worker_launch_denied","worker_launch_expired","worker_launch_pre_stop","worker_launch_stop"):
        launch=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE=launch_mode),
                              timeout=8,capture_output=True,text=True)
        print(launch.stdout,end="")
        print(launch.stderr,end="",file=sys.stderr)
        if launch.returncode or f"THERMION_SDK_WEB_LAUNCH_CASE {launch_mode} 4/4" not in launch.stdout.splitlines():
            raise RuntimeError("actual worker launch gate failed: "+launch_mode)
    print("THERMION_SDK_WEB_LAUNCH_GATES 16/16")
    for startup_mode in ("async_startup_denied","async_startup_revoke"):
        startup=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE=startup_mode),
                               timeout=8,capture_output=True,text=True)
        print(startup.stdout,end="")
        print(startup.stderr,end="",file=sys.stderr)
        if startup.returncode or f"THERMION_SDK_ASYNC_STARTUP_CASE {startup_mode} 7/7" not in startup.stdout.splitlines():
            raise RuntimeError("actual async owner startup gate failed: "+startup_mode)
    print("THERMION_SDK_ASYNC_STARTUP_GATES 14/14")
    async_wake=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="async_wake"),
                              timeout=8,capture_output=True,text=True)
    print(async_wake.stdout,end="")
    print(async_wake.stderr,end="",file=sys.stderr)
    if async_wake.returncode or "THERMION_SDK_ASYNC_WAKE 7/7" not in async_wake.stdout.splitlines():
        raise RuntimeError("actual asynchronous owner finite wake failed")
    if "THERMION_SDK_ASYNC_HANDOFF_WAKE_WITNESS between_calls=1 no_ticket=1 no_wait=1 root_live=1" not in async_wake.stdout.splitlines():
        raise RuntimeError("final upper handoff before ordinary root wait absent")
    async_retirement=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="async_retirement"),
                                    timeout=14,capture_output=True,text=True)
    print(async_retirement.stdout,end="")
    print(async_retirement.stderr,end="",file=sys.stderr)
    if async_retirement.returncode or "THERMION_SDK_ASYNC_RETIREMENT 11/11" not in async_retirement.stdout.splitlines():
        raise RuntimeError("actual asynchronous owner retirement continuity failed")
    async_ready=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="async_ready"),
                            timeout=12,capture_output=True,text=True)
    print(async_ready.stdout,end="")
    print(async_ready.stderr,end="",file=sys.stderr)
    if async_ready.returncode or "THERMION_SDK_ASYNC_READY 33/33" not in async_ready.stdout.splitlines() or "THERMION_SDK_ASYNC_DIAGNOSTIC_WITNESS owner=1 foreign_refused=1 pending=1 drained=1 released=1 linux_stack_unavailable=1" not in async_ready.stdout.splitlines():
        raise RuntimeError("actual exact asynchronous completion readiness failed")
    if "THERMION_SDK_ASYNC_HANDOFF_READY_WITNESS terminal_ticket_pending=1 priority=1 drained=1 foreign_refused=1" not in async_ready.stdout.splitlines():
        raise RuntimeError("terminal ticket disposition handoff absent")
    if "THERMION_PREVIEW_TERMINAL ticket=drained worker=released min_untouched_stack_bytes=unavailable" not in async_ready.stdout.splitlines():
        raise RuntimeError("actual owner-local terminal report absent")
    async_terminal=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="async_terminal_progress"),
                                timeout=12,capture_output=True,text=True)
    print(async_terminal.stdout,end="")
    print(async_terminal.stderr,end="",file=sys.stderr)
    if async_terminal.returncode or "THERMION_SDK_ASYNC_TERMINAL_PROGRESS 9/9" not in async_terminal.stdout.splitlines() or "THERMION_SDK_ASYNC_TERMINAL_PROGRESS_WITNESS worker_live=1 owner_yield=1 exact_drain=1 peer_eof=1 no_dispatch=1 settled_nonblocking=1" not in async_terminal.stdout.splitlines():
        raise RuntimeError("actual owner-terminal worker progression failed")
    if "THERMION_SDK_ASYNC_HANDOFF_UPPER_WITNESS result_driven=1 settled_release=1 stable=1 no_dispatch=1" not in async_terminal.stdout.splitlines():
        raise RuntimeError("upper task disposition-driven terminal progression absent")
    for entry_mode,expected,witness in (
        ("async_entry",25,"THERMION_SDK_ASYNC_ENTRY_WITNESS unarmed=1 foreign=1 wrong_root=1 duplicate=1 null=1 stop=1 exact_drain=1 released=1 terminal=1"),
        ("async_entry_denied",11,"THERMION_SDK_ASYNC_ENTRY_DENIED_WITNESS one_shot=1 uncertain=1 no_task=1 foreign_refused=1"),
    ):
        entry=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE=entry_mode),
                             timeout=12,capture_output=True,text=True)
        print(entry.stdout,end="")
        print(entry.stderr,end="",file=sys.stderr)
        if entry.returncode or f"THERMION_SDK_ASYNC_ENTRY_CASE {entry_mode} {expected}/{expected}" not in entry.stdout.splitlines() or witness not in entry.stdout.splitlines():
            raise RuntimeError("shared asynchronous entry lifecycle failed")
        if entry_mode=="async_entry" and "THERMION_SDK_ASYNC_STATUS_OWNER_WITNESS active_refused=1 cleanup_refused=1 exact_binding=1 released_stale=1 superseded=1 loss_refused=1" not in entry.stdout.splitlines():
            raise RuntimeError("shared asynchronous status ownership witness absent")
    async_preview=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="async_preview"),
                                 timeout=14,capture_output=True,text=True)
    print(async_preview.stdout,end="")
    print(async_preview.stderr,end="",file=sys.stderr)
    if async_preview.returncode or "THERMION_SDK_ASYNC_PREVIEW 17/17" not in async_preview.stdout.splitlines():
        raise RuntimeError("actual asynchronous preview qualification failed")
    async_stop=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="async_owner_stop"),
                              timeout=8,capture_output=True,text=True)
    print(async_stop.stdout,end="")
    print(async_stop.stderr,end="",file=sys.stderr)
    if async_stop.returncode or "THERMION_SDK_ASYNC_OWNER_STOP 8/8" not in async_stop.stdout.splitlines():
        raise RuntimeError("actual asynchronous owner STOP qualification failed")
    # Exact shared selected startup on SDK Linux, without a server or
    # certificate generation for this additional non-network check.
    proc=subprocess.run([str(binary)],env=dict(os.environ,THM_TLS_CASE="selected_boot"),
                        timeout=8,capture_output=True,text=True)
    print(proc.stdout,end="")
    print(proc.stderr,end="",file=sys.stderr)
    if proc.returncode or "THERMION_SDK_SELECTED_BOOT PASS" not in proc.stdout:
        raise RuntimeError("selected runtime boot failed")
    if "THERMION_SDK_SELECTED_LOCAL_PANEL 42/42" not in proc.stdout.splitlines():
        raise RuntimeError("actual selected local panel journeys absent")
    if "THERMION_SDK_SELECTED_APPLICATION 23/23" not in proc.stdout.splitlines():
        raise RuntimeError("selected application journeys absent")
    if proc.stdout.splitlines().count("THERMION_LOCAL_SAFETY_REGRESSION 13/13 PASS") != 1:
        raise RuntimeError("selected mock local safety regression absent or duplicated")
    if "THERMION_SDK_SELECTED_CONNECTIVITY 31/31" not in proc.stdout.splitlines():
        raise RuntimeError("selected connectivity journeys absent")
    connectivity = "THERMION_SELECTED_CONNECTIVITY wifi=unconfigured transport=unavailable api=unavailable trust=not_admitted printer=unconfigured advisory=unavailable"
    lines = [line for line in proc.stdout.splitlines() if line.startswith("THERMION_SELECTED_CONNECTIVITY ")]
    if not lines or any(line != connectivity for line in lines):
        raise RuntimeError("contradictory selected connectivity publication")
    profile = "THERMION_SELECTED_APPLICATION profile=non_actuating_unconfigured manifest_schema=1 status_schema=1"
    if proc.stdout.splitlines().count(profile) != 1:
        raise RuntimeError("selected boot application identity absent or duplicated")
    expected_features = (
        ("identity", 1, "selected", "profile_only"),
        ("status", 1, "selected", "owner_local_read_only"),
        ("diagnostics", 1, "selected", "console_mock_observation"),
        ("local_presentation", 1, "selected", "console_overview_fixture_navigation"),
        ("embedded_web", 1, "selected", "static_asset_fixture_browser"),
        ("connectivity_readiness", 1, "selected", "unconfigured_read_only"),
        ("preferences", 1, "conditional", "unavailable_mock_fixture_only"),
        ("printer_advisory", 0, "conditional", "unconfigured_no_selected_provider"),
        ("external_transport", 0, "gated", "unavailable_no_listener_or_credentials"),
        ("physical_input_indicator", 0, "gated", "unavailable"),
        ("device_control", 0, "gated", "not_admitted"),
        ("flash_ota", 0, "gated", "not_admitted"),
        ("usb_flasher", 0, "omitted", "out_of_scope"),
    )
    manifest = [line for line in proc.stdout.splitlines() if line.startswith("THERMION_SELECTED_FEATURE ")]
    expected_manifest = [f"THERMION_SELECTED_FEATURE id={i} required={r} disposition={d} surface={s}"
                         for i, r, d, s in expected_features]
    if manifest != expected_manifest:
        raise RuntimeError("actual selected feature manifest differs from admitted scope")
    expected_local_pages = (
        "THERMION_SELECTED_LOCAL_PANEL page=overview thermal=mock_denial_observed sensor=unavailable wifi=unconfigured physical=not_verified",
        "THERMION_SELECTED_LOCAL_PANEL page=identity product=THERMION device=unknown firmware=unknown board=unqualified",
        "THERMION_SELECTED_LOCAL_PANEL page=diagnostics thermal=mock_denial_observed temperature=unavailable outputs=unobserved transport=unavailable",
        "THERMION_SELECTED_LOCAL_PANEL page=settings preferences=unavailable display_preference=unknown detail=unknown persistence=not_requested",
    )
    if any(page not in proc.stdout.splitlines() for page in expected_local_pages):
        raise RuntimeError("actual selected local panel content absent")
    if "THERMION_SDK_SELECTED_STATUS_DELIVERY_WITNESS borrowed=1 exact_once=1 reentry_refused=1 stop_preserved=1 failed_sink_retired=1" not in proc.stdout.splitlines():
        raise RuntimeError("selected synchronous borrowed status delivery missing")
    if "THERMION_SDK_SELECTED_STATUS_IDENTITY_WITNESS explicit=1 one_use=1 naked_refused=1 replay_refused=1 superseded=1 stop=1 loss=1 invalid=1" not in proc.stdout.splitlines():
        raise RuntimeError("selected exact status identity and notification priority evidence missing")
    boot_status=[line.removeprefix("THERMION_SELECTED_LOCAL_STATUS ") for line in proc.stdout.splitlines()
                 if line.startswith("THERMION_SELECTED_LOCAL_STATUS ")]
    if len(boot_status)!=1:
        raise RuntimeError("selected real startup status must be delivered exactly once")
    boot_projection=json.loads(boot_status[0])
    if (boot_projection.get("schema")!=1 or
        boot_projection.get("wifi")!="unconfigured" or
        boot_projection.get("printer")!="unconfigured" or
        boot_projection.get("thermal")!="mock_denial_observed" or
        boot_projection.get("transport")!="unavailable" or boot_projection.get("logical_stop")!="asserted_mock" or
        boot_projection.get("physical_acceptance")!="not_verified"):
        raise RuntimeError("selected real startup status projection invalid")
    steady=[line.removeprefix("THERMION_SELECTED_STEADY_STATUS ") for line in proc.stdout.splitlines()
            if line.startswith("THERMION_SELECTED_STEADY_STATUS ")]
    if len(steady)!=1 or json.loads(steady[0])!=boot_projection:
        raise RuntimeError("selected steady handoff status missing or contradictory")
    if "THERMION_SDK_SELECTED_STEADY_WAKE PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected steady wake priority/continuity evidence missing")
    if "THERMION_SDK_SELECTED_MIXED_STEADY PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected shared steady presentation/STOP/loss evidence missing")
    if "THERMION_SDK_SELECTED_SESSION_REENTRY PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected synchronous owner session reentry evidence missing")
    if "THERMION_SDK_SELECTED_SESSION_REVOCATION PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected terminal SDK owner revocation evidence missing")
    if "THERMION_SDK_SELECTED_SESSION_TYPED_READ PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected typed GET/HEAD session evidence missing")
    if "THERMION_SDK_SELECTED_SESSION_PREVIEW_METADATA PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected one-shot preview metadata evidence missing")
    if "THERMION_SDK_SELECTED_STARTUP_STATUS_FAILURES PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected real startup failure evidence missing")
    if "THERMION_SDK_SELECTED_MIXED_INPUT PASS" not in proc.stdout.splitlines():
        raise RuntimeError("selected mixed input stream evidence missing")
    if "THERMION_SDK_SELECTED_INPUT_LOSS PASS" not in proc.stdout:
        raise RuntimeError("selected runtime input loss missing")
    if "THERMION_SDK_SELECTED_BOARD_UNAVAILABLE PASS" not in proc.stdout:
        raise RuntimeError("selected board provider disposition missing")
    if "THERMION_SDK_SELECTED_OWNER_RETIRED PASS" not in proc.stdout:
        raise RuntimeError("selected owner retirement disposition missing")
    if "THERMION_SDK_SELECTED_OWNER_ADAPTER PASS" not in proc.stdout:
        raise RuntimeError("selected SDK owner adapter evidence missing")
    if "THERMION_SDK_SELECTED_STATIC_WEB_PREVIEW PASS" not in proc.stdout:
        raise RuntimeError("selected static local web preview missing")
    if "THERMION_SDK_SELECTED_REPORT_SCOPE PASS" not in proc.stdout or "THERMION incorrect diagnostic report" in proc.stdout:
        raise RuntimeError("selected report scope refusal missing or foreign output emitted")
    lines=proc.stdout.splitlines()
    reports=[line for line in lines if line.startswith("THERMION_SELECTED_RUNTIME INHIBITED_UNCONFIGURED ")]
    previews=[line for line in lines if line.startswith("THERMION_SELECTED_WEB preview=static_only transport=unavailable gzip_bytes=")]
    if len(reports)!=3 or len(set(reports))!=1 or len(previews)!=3 or len(set(previews))!=1:
        raise RuntimeError("selected startup/steady publication differs or terminal path published")
    if not previews[0].rsplit("=",1)[1].isdigit() or int(previews[0].rsplit("=",1)[1])<=0:
        raise RuntimeError("selected preview size invalid")
    expected_meta="THERMION_SELECTED_STEADY_PREVIEW scope=metadata_only method=HEAD status=200 transport=unavailable gzip_bytes="+previews[0].rsplit("=",1)[1]
    metadata=[line for line in lines if line.startswith("THERMION_SELECTED_STEADY_PREVIEW ")]
    if metadata!=[expected_meta] or "THERMION_SDK_SELECTED_HANDOFF_DELIVERY PASS" not in lines:
        raise RuntimeError("selected shared handoff metadata/delivery evidence missing or contradictory")
    if "THERMION_SDK_SELECTED_CALLBACK_ISOLATION PASS" not in lines:
        raise RuntimeError("selected lower SDK callback isolation evidence missing")
    if lines.count("THERMION_SDK_SELECTED_PRESENTATION_DISPATCH PASS") != 1:
        raise RuntimeError("selected single presentation dispatch evidence missing")
    unavailable=[line for line in lines if line.startswith("THERMION_SELECTED_RUNTIME INHIBITED_WITNESS_UNAVAILABLE ")]
    if (len(unavailable)!=2 or
            sum("thermal=stale " in line for line in unavailable)!=1 or
            sum("thermal=unavailable " in line for line in unavailable)!=1 or
            any("api=unavailable printer=unconfigured" not in line for line in unavailable) or
            "thermal=mock_denial_observed" not in reports[0] or
            "api=unavailable printer=unconfigured" not in reports[0] or
            lines.count("THERMION_SELECTED_WEB preview=unavailable transport=unavailable")!=2 or
            "THERMION_SDK_SELECTED_EVIDENCE_INVALIDATION PASS" not in lines):
        raise RuntimeError("selected evidence invalidation or unavailable capabilities missing")
    # Independently parse actual bounded fixture JSON, then cross-check
    # all fields against the local publication and known unavailable scope.
    status_pairs = [line.split(" ", 2)[1:] for line in lines
                    if line.startswith("THERMION_SDK_SELECTED_STATUS_JSON ")]
    if len(status_pairs) != 3 or {pair[0] for pair in status_pairs} != {"observed", "unavailable", "stale"}:
        raise RuntimeError("selected status projection cases missing")
    invariant = dict(schema=1, scope="selected_local_fixture", logical_stop="asserted_mock",
                     board="unqualified", sensor="unavailable", temperature=None,
                     heater="unobserved", fan="unobserved", wifi="unconfigured",
                     display="disabled", api="unavailable", printer="unconfigured",
                     transport="unavailable", physical_acceptance="not_verified")
    for label, payload in status_pairs:
        thermal = "mock_denial_observed" if label == "observed" else label
        expected = dict(invariant, thermal=thermal,
                        preview="static_only" if label == "observed" else "unavailable")
        value = json.loads(payload)
        if len(payload.encode("utf-8")) > 512 or value != expected:
            raise RuntimeError("selected bounded status payload differs: " + label)
        local = reports[0] if label == "observed" else next(
            line for line in unavailable if "thermal=" + thermal + " " in line)
        fields = dict(item.split("=", 1) for item in local.split() if "=" in item)
        if any(value.get(key) != val for key, val in fields.items()):
            raise RuntimeError("selected local and API projection differ: " + label)
    if "THERMION_SDK_SELECTED_STATUS_PROJECTION PASS" not in lines:
        raise RuntimeError("selected status projection lifecycle not verified")
    print("THERMION_SDK_SELECTED_STATUS_PROJECTION 3/3")
    for marker in ("THERMION_SDK_SELECTED_EMPTY_NOTIFICATION PASS",
                   "THERMION_SDK_SELECTED_CLOCK_FAILED PASS",
                   "THERMION_SDK_SELECTED_PUBLICATION_FAILURE PASS",
                   "THERMION_SDK_DASHBOARD_DEADLINE 2/2 PASS"):
        if marker not in lines:
            raise RuntimeError("missing selected terminal evidence: "+marker)
    print("THERMION_SDK_SELECTED_PUBLICATION 2/2")
    if "THERMION_SDK_SELECTED_NOTIFICATION_INVALID PASS" not in proc.stdout:
        raise RuntimeError("selected malformed notification retirement missing")
    if "THERMION_SDK_SELECTED_THERMAL_DENIAL PASS" not in proc.stdout:
        raise RuntimeError("selected thermal denial disposition missing")
    if "board=unqualified sensor=unavailable heater=unobserved fan=unobserved" not in proc.stdout:
        raise RuntimeError("selected runtime diagnostic disposition missing")
    with tempfile.TemporaryDirectory() as tmp:
        directory=pathlib.Path(tmp)
        root(directory,"root")
        root(directory,"other")
        (directory/"index").touch()
        (directory/"serial").write_text("01\n")
        (directory/"new").mkdir()
        (directory/"ca.conf").write_text("""[ca]
default_ca=local
[local]
database=index
serial=serial
new_certs_dir=new
certificate=root.pem
private_key=root.key
default_md=sha256
default_days=1
policy=policy
x509_extensions=leaf
unique_subject=no
[policy]
commonName=supplied
[leaf]
basicConstraints=critical,CA:FALSE
keyUsage=critical,digitalSignature
extendedKeyUsage=serverAuth
subjectAltName=DNS:thermion.test
""")
        now=dt.datetime.now(dt.timezone.utc)
        issue(directory,"valid",now-dt.timedelta(hours=1),now+dt.timedelta(days=1))
        issue(directory,"expired",now-dt.timedelta(days=2),now-dt.timedelta(days=1))
        product_api_verify(binary,directory)
        for mode in ("valid","ca","name","expired","query","abrupt","trailing","moon","revoked"):
            execute(binary,directory,mode)
        for _ in range(2):
            execute(binary,directory,"moon",publish=False)
    print("THERMION_SDK_MOON_REPEATS 3/3 PASS")
    print("THERMION_SDK_TLS_RUNTIME 9/9")
if __name__=="__main__":
    main()
