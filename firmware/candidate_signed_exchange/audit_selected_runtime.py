"""Separate selected-runtime image evidence; no target execution or flash."""
import hashlib,json,os,pathlib,re,shlex,subprocess,sys
from stack_evidence import stack_for_command
from selected_image_fit import audit_image_fit
root=pathlib.Path(sys.argv[1]).resolve()
sdk=pathlib.Path(os.environ["IDF_PATH"]).resolve()
build=root/"build"
fixture_lines=[line for line in pathlib.Path(sys.argv[2]).read_text().splitlines()
               if line.startswith("THERMION_SIGNED_EXCHANGE_TARGET_LINK ")]
assert len(fixture_lines)==1
fixture=json.loads(fixture_lines[0].split(" ",1)[1])
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
assert digest(root/"dependencies.lock")==fixture["dependency_lock_sha256"]
expected=dict(fixture["first_party"])
for path in ("candidate_signed_exchange/main/entry.cpp",
             "candidate_signed_exchange/main/candidate_update_fixture.cpp",
             "candidate_signed_target/main/fixture.cpp"):
    del expected[path]
entry="candidate_signed_exchange/main/selected_runtime.cpp"
expected[entry]=digest(root/"main/selected_runtime.cpp")
sampler="sdk_wifi_probe/sdk_resource_sample.cpp"
expected[sampler]=digest(root.parent/sampler)
board_units=("target_mock/components/thm_board/mock_board.cpp",
             "target_mock/components/thm_hal/mock_hal.cpp")
for path in board_units:expected[path]=digest(root.parent/path)
# Selected startup now reaches these existing thermal units. Match
# explicitly retained function names, not merely each unit's top frame.
thermal_units={
    "candidate_signed_exchange/main/candidate_application.cpp":(
        ("CandidateApplication::observe_unconfigured_thermal(",),
        ("CandidateApplication::observe_safety(", "CandidateApplication::evaluate_thermal_denial(",
         "CandidateApplication::unconfigured_thermal_denial_observed(")),
    "candidate_signed_exchange/main/platform_clock.cpp":(
        ("platform_monotonic_tick(",),()),
    "host/components/thm_sensor/mock_sensor.cpp":(
        ("MockSensor::snapshot(", "MockSensor::control_snapshot("),()),
    "host/components/thm_safety/mock_safety.cpp":(("MockSafety::evaluate(",),()),
    "host/components/thm_output_gate/mock_output_gate.cpp":(
        ("MockOutputGate::observe(",),("MockOutputGate::evaluate(",)),
    "host/components/thm_regulation/mock_regulation.cpp":(
        ("MockRegulationBoundary::evaluate(",),("MockRegulation::evaluate(",)),
    "host/components/thm_heater/mock_heater.cpp":(("MockHeater::evaluate(",),()),
    "host/components/thm_fan/mock_fan.cpp":(("MockFan::evaluate(",),()),
}
found={};entry_stack=None;sampler_stack=None;thermal_stack={}
component=root/"managed_components/espressif__libsodium"
for c in json.loads((build/"compile_commands.json").read_text()):
    p=pathlib.Path(c["file"])
    if not p.is_absolute():p=pathlib.Path(c["directory"])/p
    p=p.resolve()
    if p.is_relative_to(component) or p.is_relative_to(sdk):continue
    assert p.is_relative_to(root.parent),p
    rel=p.relative_to(root.parent).as_posix()
    if rel in {"candidate_signed_exchange/build/project_elf_src_esp32c3.c",
               "candidate_signed_exchange/build/x509_crt_bundle.S"}:continue
    assert rel in expected and rel not in found,rel
    args=c.get("arguments") or shlex.split(c["command"])
    assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
    assert any(pathlib.Path(x).name=="riscv32-esp-elf-g++" for x in args[:3])
    found[rel]=digest(p)
    if rel==entry:entry_stack=stack_for_command(c,args,build,
        ("void app_main()", "report_boot_reset()", "report_boot_heap()", "report_boot_stack()"))
    if rel==sampler:sampler_stack=stack_for_command(c,args,build)
    if rel in thermal_units:
        thermal_stack[rel]=stack_for_command(c,args,build,*thermal_units[rel])
assert found==expected and entry_stack is not None and sampler_stack is not None
assert thermal_stack.keys()==thermal_units.keys()
assert not entry_stack['dynamic_unbounded'],entry_stack
assert all(not v['dynamic_unbounded'] for v in thermal_stack.values()),thermal_stack
config=(root/"sdkconfig").read_text()
for pattern in (r"^CONFIG_LIBC_PICOLIBC=y$",r"^CONFIG_MBEDTLS_HAVE_TIME_DATE=y$",
                r'^CONFIG_IDF_TARGET="esp32c3"$',r"^CONFIG_COMPILER_OPTIMIZATION_SIZE=y$"):
    assert re.search(pattern,config,re.M),pattern
main_stack=re.findall(r"^CONFIG_ESP_MAIN_TASK_STACK_SIZE=([1-9][0-9]*)$",config,re.M)
assert len(main_stack)==1,"missing or ambiguous configured main task stack"
elf=build/"thm_selected_runtime.elf"
binary=build/"thm_selected_runtime.bin"
assert elf.is_file() and binary.is_file() and binary.stat().st_size>0
fit=audit_image_fit(config,(build/"partition_table/partition-table.bin").read_bytes(),binary.stat().st_size)
symbols=subprocess.check_output(["riscv32-esp-elf-nm","-C","--defined-only",str(elf)],text=True)
for name in ("app_main","CandidateApplication::local_stop(","CandidateApplication::local_dashboard(",
             "CandidateApplication::poll_network_turn(","CandidateApplication::observe_unconfigured_thermal(",
             "thm::MockSensor::snapshot(", "thm::MockSensor::control_snapshot(",
             "thm::MockSafety::evaluate(", "thm::MockOutputGate::observe(",
             "thm::MockRegulationBoundary::evaluate(", "thm::MockHeater::evaluate(", "thm::MockFan::evaluate(",
             "thm::MockBoard::observe() const",
             "thm::MockHal::raw(","thm::MockHal::local_input() const", "thm::MockHal::feedback() const",
             "thm::MockHal::input_available() const","thm::MockHal::indicator_available() const","NotifyWait","thm::sample_internal_heap(","report_boot_heap()", "report_boot_reset()", "esp_reset_reason", "report_boot_stack()", "uxTaskGetStackHighWaterMark"):
    assert name in symbols,name
for name in ("exchange_fixture()","candidate_signed_fixture()","candidate_update_fixture()",
             "SdkStationLifecycle::prepare(","CandidateApplication::begin_local_wifi_setup(",
             "CandidateApplication::begin_lan_printer_tls(","SdkOtaStager::stage("):
    assert name not in symbols,name
sections={}
for line in subprocess.check_output(["riscv32-esp-elf-size","-A",str(elf)],text=True).splitlines():
    m=re.match(r"^\s*(\.[\w.]+)\s+(\d+)\s+\d+\s*$",line)
    if m:sections[m[1]]=int(m[2])
assert sections and ".thm_layout_evidence" not in sections and ".thm_printer_layout" not in sections
print("THERMION_SELECTED_RUNTIME_LINK "+json.dumps({
    "scope":"SELECTED_NON_ACTUATING_RUNTIME_LINK_AND_IMAGE_ONLY",
    "first_party_units":len(found),"first_party":found,
    "shared_source_units":len(found.keys() & fixture["first_party"].keys()),
    "selected_only_source_units":sorted(found.keys()-fixture["first_party"].keys()),
    "board_provider_headers":{p:digest(root.parent/p) for p in (
        "target_mock/components/thm_board/include/thm/mock_board.hpp",
        "target_mock/components/thm_hal/include/thm/mock_hal.hpp")},
    "resource_sampler_header_sha256":digest(root.parent/"sdk_wifi_probe/sdk_resource_sample.hpp"),
    "resource_sampler_stack":sampler_stack,
    "entry_stack":entry_stack,"section_bytes":sections,
    "reset_reason_report":{"scope":"SDK_RAW_RESET_REASON_LINK_ONLY",
                           "runtime_executed":False,"fault_cause_verified":False,
                           "startup_paths":["ready","refused"]},
    "main_task_stack_report":{"scope":"SDK_MAIN_TASK_MINIMUM_FREE_BYTES_LINK_ONLY",
                              "configured_bytes":int(main_stack[0]),
                              "runtime_executed":False,"runtime_high_water_measured":False,
                              "full_runtime_bound":False},
    "thermal_startup_stack":{
        "scope":"SELECTED_BUILD_PER_FUNCTION_GCC_FRAME_RECORDS_ONLY",
        "units":thermal_stack,"unit_count":len(thermal_stack),
        "configured_main_task_stack_bytes":int(main_stack[0]),
        "dynamic_unbounded_in_observed_units":sum(v["dynamic_unbounded"] for v in thermal_stack.values()),
        "call_chain_bound":False,"runtime_high_water_measured":False},
    "elf_bytes":elf.stat().st_size,"elf_sha256":digest(elf),
    "image_bytes":binary.stat().st_size,"image_sha256":digest(binary),
    "generated_partition_fit":fit,
    "dependency_lock_sha256":fixture["dependency_lock_sha256"],
    "fixture_elf_sha256":fixture["elf_sha256"],"sdkconfig_sha256":digest(root/"sdkconfig"),
    "runtime_executed":False,"physical_operation_authorized":False,
    "artifact_uploaded":False,"product_acceptance":False},sort_keys=True))
