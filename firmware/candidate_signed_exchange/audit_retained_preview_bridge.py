"""Matched isolated retained ESP32-C3 bridge ELF evidence; never execute or package."""
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
from stack_evidence import object_path, stack_for_command

root = Path(sys.argv[1]).resolve()
build = root / "build"
sdk = Path(os.environ["IDF_PATH"]).resolve()
component = root / "managed_components/espressif__libsodium"
rows = [line for line in Path(sys.argv[2]).read_text().splitlines()
        if line.startswith("THERMION_SELECTED_RUNTIME_LINK ")]
assert len(rows) == 1
selected = json.loads(rows[0].split(" ", 1)[1])

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

assert digest(root / "dependencies.lock") == selected["dependency_lock_sha256"]
assert digest(root / "sdkconfig") == selected["sdkconfig_sha256"]
found = {}
frames = None
for command in json.loads((build / "compile_commands.json").read_text()):
    path = Path(command["file"])
    if not path.is_absolute():
        path = Path(command["directory"]) / path
    path = path.resolve()
    if path.is_relative_to(sdk) or path.is_relative_to(component):
        continue
    assert path.is_relative_to(root.parent)
    rel = path.relative_to(root.parent).as_posix()
    if rel in {"candidate_signed_exchange/build/project_elf_src_esp32c3.c",
               "candidate_signed_exchange/build/x509_crt_bundle.S"}:
        continue
    assert rel in selected["first_party"] and rel not in found, rel
    args = command.get("arguments") or shlex.split(command["command"])
    assert [x for x in args if x.startswith("-std=")][-1] == "-std=gnu++23"
    found[rel] = digest(path)
    if rel == "candidate_signed_exchange/main/sdk_async_preview_target_probe.cpp":
        frames = stack_for_command(command,args,build,
            ("thm_async_target_domain_arm","thm_async_target_domain_turn","thm_async_target_domain_diagnostic","thm_async_target_domain_present","thm_selected_status_request_probe",
             "::advance_impl(", "::advance_active(", "::advance_retired(", "::advance_terminal(",
             "::wait_cleanup_or_completion("))
        status_frames=frames["matched_function_records"]["thm_selected_status_request_probe"]
        assert status_frames and all(row["kind"]=="static" for row in status_frames),status_frames
        assert not frames["dynamic_unbounded"]
        # Match all GCC clones; no absent record counts as a zero-byte frame.
        # Rev657 retained probe unit maximum: 720 B (advance_impl).
        # Require a strict improvement, not just a renamed/moved large frame.
        assert frames["largest_frames"][0]["bytes"] < 720, frames["largest_frames"]
        for name in ("::advance_impl(", "::advance_active(", "::advance_retired(",
                     "::advance_terminal(", "::wait_cleanup_or_completion("):
            assert all(row["kind"] == "static" and row["bytes"] < 720
                       for row in frames["matched_function_records"][name]), name
    if rel == "candidate_signed_exchange/main/selected_runtime.cpp":
        undefined = subprocess.check_output(
            ["riscv32-esp-elf-nm","-u","-C",str(object_path(command,args,build))], text=True)
        assert not any(x in undefined for x in (
            "SdkAsyncPreview", "SdkWebWorkerTask", "SdkWebWorkerOwnerPort", "thm_async_target_", "WebTcpWorker",
            "thm_selected_status_request_probe"))
assert found == selected["first_party"] and frames is not None
elf = build / "thm_retained_preview_bridge.elf"
assert elf.is_file() and not elf.with_suffix(".bin").exists()
symbols = subprocess.check_output(
    ["riscv32-esp-elf-nm","-S","-C","--defined-only",str(elf)], text=True)
for required in ("thm_async_target_domain_arm","thm_async_target_domain_turn","thm_async_target_domain_diagnostic","thm_async_target_domain_present","thm_selected_status_request_probe",
                 "SdkWebWorkerTask::entry(", "SdkWebWorkerTask::start(",
                 "SdkWebWorkerTask::claim_owner(", "SdkWebWorkerOwnerPort::bind(",
                 "WebTcpWorker::turn(", "WebWorkerChannel::submit(",
                 "xTaskCreateStaticPinnedToCore","lwip_socket","lwip_accept",
                 "lwip_recv","lwip_send","lwip_close"):
    assert required in symbols, required
for forbidden in ("target_preview_layout","target_bridge_layout","thm_async_target_arm_probe",
                  "thm_async_target_turn_probe","httpd_start","exchange_fixture()",
                  "candidate_update_fixture()","SdkStationLifecycle::prepare(",
                  "CandidateApplication::begin_local_wifi_setup(",
                  "CandidateApplication::begin_lan_printer_tls(","SdkOtaStager::stage("):
    assert forbidden not in symbols, forbidden

def reservation(suffix):
    matches = [line.split(maxsplit=3) for line in symbols.splitlines()
               if line.endswith(suffix) and "guard variable for" not in line]
    assert len(matches) == 1 and len(matches[0]) == 4 and matches[0][2] in "bBdD", matches
    return int(matches[0][1],16)

storage = {
    "worker_stack": reservation("target_worker_stack"),
    "worker_tcb": reservation("target_worker_tcb"),
    "worker_channel_domain": reservation("SdkWebWorkerTask::instance()::domain"),
    "preview_composition_slot": reservation("target_domain_slot()::slot"),
    "entry_owner": reservation("target_domain_owner"),
    "entry_claim": reservation("target_domain_claimed"),
}
assert storage["worker_stack"] == 4096
assert storage["worker_tcb"] > 0 and storage["worker_channel_domain"] > 0
probe = selected["async_preview_target_probe"]
assert storage["preview_composition_slot"] >= probe["preview_object_bytes"] + probe["bridge_object_bytes"]
sections = {}
for line in subprocess.check_output(["riscv32-esp-elf-size","-A",str(elf)],text=True).splitlines():
    match = re.match(r"^\s*(\.[\w.]+)\s+(\d+)\s+\d+\s*$",line)
    if match:
        sections[match[1]] = int(match[2])
tracked = (".dram0.bss",".dram0.data",".iram0.text",".flash.text",".flash.rodata")
delta = {key: sections[key] - selected["section_bytes"][key] for key in tracked}
assert delta[".dram0.bss"] + delta[".dram0.data"] >= sum(storage.values())
print("THERMION_RETAINED_PREVIEW_BRIDGE_LINK "+json.dumps({
    "scope":"ISOLATED_UNCALLED_C3_BRIDGE_ELF_ONLY",
    "source_commit":os.environ["THERMION_SOURCE_COMMIT"],
    "elf_bytes":elf.stat().st_size,"elf_sha256":digest(elf),
    "first_party_units":len(found),"same_first_party_sources":True,
    "same_sdkconfig":True,"same_dependency_lock":True,
    "static_storage_bytes":storage,"total_named_storage_bytes":sum(storage.values()),
    "section_bytes":{key:sections[key] for key in tracked},"delta_from_selected_bytes":delta,
    "compiler_frames":frames,"selected_entry_references_bridge":False,
    "status_request_probe_retained":True,"status_request_probe_selected_registered":False,
    "status_request_probe_executed_on_c3":False,
    "selected_registered":False,"runtime_executed":False,
    "image_created":False,"heap_measured":False,"runtime_stack_measured":False,
    "artifact_uploaded":False,"physical_operation_authorized":False
},sort_keys=True))
