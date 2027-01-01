"""Matched selected build-only boot instrumentation comparison; no execution."""
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

from selected_reproducibility import EPOCH, IMAGE, SDK, PROJECT, evidence, require
from stack_evidence import stack_for_command

OPTION = "-DTHERMION_SELECTED_BOOT_METRICS="
ENTRY = "/work/firmware/candidate_signed_exchange/main/selected_runtime.cpp"
SECTIONS = (".flash.text", ".flash.rodata", ".dram0.data", ".dram0.bss", ".iram0.text")
OPTIONAL = ("report_boot_heap()", "report_heap_sample(", "report_boot_stack()",
            "thm::sample_internal_heap_pair(")
REQUIRED = ("app_main", "selected_runtime_startup", "selected_runtime_publish_status", "selected_runtime_publish_steady_status", "SelectedRuntimeOwnerSession<", "report_boot_reset()", "esp_reset_reason",
            "CandidateApplication::local_stop(", "CandidateApplication::local_dashboard(",
            "CandidateApplication::poll_network_turn(", "CandidateApplication::observe_unconfigured_thermal(",
            "thm::MockSafety::evaluate(", "thm::MockOutputGate::observe(",
            "thm::MockHeater::evaluate(", "thm::MockFan::evaluate(",
            "thm::plan_web_preview(", "thm::MockBoard::observe() const", "NotifyWait")
FORBIDDEN = ("exchange_fixture()", "candidate_signed_fixture()", "candidate_update_fixture()",
             "SdkStationLifecycle::prepare(", "CandidateApplication::begin_local_wifi_setup(",
             "CandidateApplication::begin_lan_printer_tls(", "SdkOtaStager::stage(",
             "httpd_start", "thm::WebPreviewTransport::", "WebTcpWorker::",
             "WebWorkerChannel::", "SdkWebWorkerTask::", "SdkAsyncPreviewOwner<",
             "thm_async_target_domain_arm", "thm_async_target_domain_turn")


def compile_identity(commands, enabled):
    normalized = []
    entry = None
    for command in commands:
        row = dict(command)
        args = row.pop("arguments", None)
        shell = row.pop("command", None)
        args = list(args) if args is not None else shlex.split(shell)
        path = (Path(row["directory"]) / row["file"]).resolve()
        flags = [x for x in args if x.startswith(OPTION)]
        if str(path) == ENTRY:
            require(entry is None and flags == [OPTION + str(int(enabled))], "wrong selected-entry metrics option")
            entry = (command, args)
        else:
            require(not flags, "metrics option leaked outside selected entry")
        row["arguments"] = [x for x in args if not x.startswith(OPTION)]
        normalized.append(row)
    require(entry is not None, "missing selected entry")
    return hashlib.sha256(json.dumps(normalized, sort_keys=True,separators=(",",":")).encode()).hexdigest(), entry


def capture(root, enabled):
    project = root / PROJECT
    require(root == Path("/work") and Path.cwd() == project, "unexpected container path")
    require(os.environ.get("THERMION_SDK_IMAGE") == IMAGE and os.environ.get("SOURCE_DATE_EPOCH")==EPOCH,
            "unpinned comparison context")
    require(subprocess.check_output(["git", "-C", os.environ["IDF_PATH"], "rev-parse", "HEAD"],text=True).strip()==SDK,
            "SDK identity mismatch")
    build=project/"build"
    if not enabled:
        require(not (build/"selected-quarantine-evidence.zip").exists(), "metrics-off package prohibited")
    elf=build/"thm_selected_runtime.elf"
    app=build/"thm_selected_runtime.bin"
    symbols=subprocess.check_output(["riscv32-esp-elf-nm","-C","--defined-only",str(elf)],text=True)
    require(all(x in symbols for x in REQUIRED), "missing retained safety/reset/provider symbols")
    require(not any(x in symbols for x in FORBIDDEN), "forbidden retained symbol")
    require(all((x in symbols)==enabled for x in OPTIONAL), "metrics symbol mismatch")
    sections={}
    for line in subprocess.check_output(["riscv32-esp-elf-size","-A",str(elf)],text=True).splitlines():
        m=re.match(r"^\s*(\.[\w.]+)\s+(\d+)\s+\d+\s*$",line)
        if m: sections[m[1]]=int(m[2])
    require(all(k in sections for k in SECTIONS),"missing static section sizes")
    commands=json.loads((build/"compile_commands.json").read_text())
    normalized, (command,args)=compile_identity(commands,enabled)
    frames=stack_for_command(command,args,build,("void app_main()", "selected_runtime_startup(", "selected_runtime_publish_status(", "selected_runtime_publish_steady_status(", "selected_runtime_handoff(", "selected_runtime_publish_steady_preview(", "SelectedRuntimeOwnerSession<Owner>::request_status(", "SelectedRuntimeOwnerSession<Owner>::advance(", "report_boot_reset()")+
                             (("report_boot_heap()", "report_boot_stack()", "report_heap_sample(") if enabled else ()))
    require(not frames["dynamic_unbounded"],"unbounded entry compiler frames")
    row={"enabled":enabled,"source_commit":os.environ["THERMION_SOURCE_COMMIT"],
         "sdk_commit":SDK,"sdk_image":IMAGE,"epoch":EPOCH,
         "sdkconfig":evidence(project/"sdkconfig"),"dependency_lock":evidence(project/"dependencies.lock"),
         "normalized_compile_commands_sha256":normalized,"compile_commands":len(commands),
         "elf":evidence(elf),"app":evidence(app),"sections":{k:sections[k] for k in SECTIONS},
         "entry_frames":frames,"required_symbols_present":True,"forbidden_symbols_absent":True,
         "optional_symbols_present":enabled,"runtime_executed":False,"artifact_uploaded":False}
    with (root/"selected-metrics-cost.json").open("x") as f:json.dump(row,f,sort_keys=True)


def compare(on, off):
    require(on["enabled"] is True and off["enabled"] is False,"wrong matched metrics arms")
    for key in ("source_commit","sdk_commit","sdk_image","epoch","sdkconfig","dependency_lock",
                "normalized_compile_commands_sha256","compile_commands"):
        require(on[key]==off[key],"matched build differs: "+key)
    require(all(x["required_symbols_present"] and x["forbidden_symbols_absent"] and
                not x["runtime_executed"] and not x["artifact_uploaded"] for x in (on,off)),
            "comparison scope mismatch")
    require(on["optional_symbols_present"] and not off["optional_symbols_present"],"optional symbol contrast absent")
    delta={k:on["sections"][k]-off["sections"][k] for k in SECTIONS}
    require(on["app"]["bytes"]>off["app"]["bytes"] and delta[".flash.text"]>0,"no retained metric cost evidence")
    return {"scope":"MATCHED_SELECTED_C3_BOOT_METRICS_STATIC_COST_ONLY","source_commit":on["source_commit"],
            "enabled":on,"disabled":off,"enabled_minus_disabled_section_bytes":delta,
            "enabled_minus_disabled_app_bytes":on["app"]["bytes"]-off["app"]["bytes"],
            "runtime_executed":False,"device_metrics_measured":False,"optimization_acceptance":False,
            "physical_operation_authorized":False,"artifact_uploaded":False,"release_authorized":False}


if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1] in ("on","off"):
        capture(Path("/work"),sys.argv[1]=="on")
    elif len(sys.argv)==4 and sys.argv[1]=="compare":
        on,off=(json.loads(Path(p).read_text()) for p in sys.argv[2:])
        print("THERMION_SELECTED_BOOT_METRICS_COST "+json.dumps(compare(on,off),sort_keys=True),flush=True)
    else:
        raise SystemExit("usage: on|off|compare ON_JSON OFF_JSON")
