"""Audit isolated component resolution and link; not target runtime."""
import hashlib,json,os,pathlib,re,shlex,shutil,subprocess,sys,tempfile
import yaml
from stack_evidence import stack_for_command, compare_resources, verify_resource_environment, object_path, parse_layout_evidence, resource_regression_report
root=pathlib.Path(sys.argv[1]).resolve()
sdk=pathlib.Path(os.environ["IDF_PATH"]).resolve()
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
lock=yaml.safe_load((root/"dependencies.lock").read_text())
dep=lock["dependencies"]["espressif/libsodium"]
assert dep["version"]=="1.0.22~1",dep
assert re.fullmatch(r"[0-9a-f]{64}",dep["component_hash"]),dep
component=root/"managed_components/espressif__libsodium"
assert component.is_dir()
license_files={p.relative_to(component).as_posix():digest(p) for p in component.rglob("LICENSE*") if p.is_file()}
assert license_files, "missing license evidence"
inventory={}
for p in component.rglob("*"):
    assert not p.is_symlink(),p
    if p.is_file(): inventory[p.relative_to(component).as_posix()]=digest(p)
tree_hash=hashlib.sha256(json.dumps(inventory,sort_keys=True,separators=(",",":")).encode()).hexdigest()
expected={"candidate_signed_exchange/main/sdk_web_worker_task.cpp","candidate_signed_exchange/main/web_tcp_worker.cpp","candidate_signed_exchange/main/web_worker_channel.cpp","candidate_signed_exchange/main/entry.cpp","candidate_signed_exchange/main/signed_http_exchange.cpp","candidate_signed_exchange/main/owned_loopback_exchange.cpp","candidate_signed_exchange/main/local_stream.cpp","candidate_signed_exchange/main/loopback_listener.cpp","candidate_signed_exchange/main/unverified_http_reply.cpp","candidate_signed_exchange/main/signed_reply_verifier.cpp","candidate_signed_exchange/main/signed_reply_server.cpp","candidate_signed_exchange/main/challenge_wire.cpp","candidate_signed_exchange/main/challenge_client.cpp","candidate_signed_exchange/main/challenge_tcp.cpp","candidate_signed_exchange/main/challenge_listener.cpp","candidate_signed_exchange/main/platform_entropy.cpp","candidate_signed_exchange/main/platform_clock.cpp","candidate_signed_exchange/main/station_network_events.cpp","candidate_signed_exchange/main/peer_provision.cpp","candidate_signed_exchange/main/blob_checkpoint.cpp","candidate_signed_exchange/main/durable_local_service.cpp","candidate_signed_exchange/main/candidate_application.cpp","candidate_signed_exchange/main/candidate_printer.cpp","candidate_signed_exchange/main/printer_http_exchange.cpp","candidate_signed_exchange/main/sdk_local_tls.cpp","candidate_signed_exchange/main/sodium_image_verifier.cpp","candidate_signed_exchange/main/candidate_update_fixture.cpp","candidate_signed_exchange/main/nvs_local_storage.cpp","candidate_signed_exchange/main/nvs_wifi_profile.cpp","candidate_signed_exchange/main/nvs_installed_manifest.cpp","candidate_signed_exchange/main/nvs_boot_runtime.cpp","candidate_signed_exchange/main/leased_ota_stager.cpp","candidate_signed_exchange/main/sdk_ota_stager.cpp","candidate_signed_exchange/main/nvs_ota_selection_journal.cpp","candidate_signed_exchange/main/boot_confirmation.cpp","candidate_signed_exchange/main/station_trial_driver.cpp","candidate_signed_exchange/main/station_lifecycle.cpp","candidate_signed_exchange/main/sdk_station_application.cpp","candidate_signed_exchange/main/sdk_boot_observation.cpp","sdk_wifi_probe/sdk_wifi_boot_preparation.cpp","sdk_wifi_probe/sdk_wifi_start_probe.cpp","sdk_wifi_probe/sdk_wifi_stop_probe.cpp","sdk_wifi_probe/sdk_wifi_drain_probe.cpp","software_candidate/components/thm_config/maintenance_config_owner.cpp","software_candidate/components/thm_platform/boot_evidence_owner.cpp","software_candidate/components/thm_storage/flash_lease_owner.cpp","software_candidate/components/thm_storage/flash_completion_witness.cpp","software_candidate/components/thm_update/update_lease_session.cpp","software_candidate/components/thm_update/maintenance_session.cpp","software_candidate/components/thm_update/update_request_owner.cpp","software_candidate/components/thm_update/configured_update_owner.cpp","software_candidate/components/thm_http/http_response_reader.cpp","software_candidate/components/thm_printer_bambu/bambu_report_observation.cpp","software_candidate/components/thm_printer_klipper/moonraker_observation.cpp","software_candidate/components/thm_printer_prusa/prusalink_observation.cpp","software_candidate/components/thm_printer_snapmaker/snapmaker_status_observation.cpp","software_candidate/components/thm_printer_snapmaker/snapmaker_status_request.cpp","candidate_signed_target/main/fixture.cpp","candidate_signed_target/main/sodium_signature_grant.cpp","software_candidate/components/thm_wifi/network_status_owner.cpp","software_candidate/components/thm_wifi/wifi_setup_owner.cpp","software_candidate/components/thm_mqtt/mqtt_message_reader.cpp","software_candidate/components/thm_http/http_api_wire.cpp","software_candidate/components/thm_mqtt/mqtt_api_wire.cpp","software_candidate/components/thm_websocket/websocket_api_wire.cpp","software_candidate/components/thm_api/api_wire_input.cpp","software_candidate/components/thm_web_ui/web_ui_proof.cpp","software_candidate/components/thm_http/api_eof_socket_ingress.cpp","software_candidate/components/thm_api/signed_http_socket_owner.cpp","software_candidate/components/thm_api/native_api_ingress.cpp","software_candidate/components/thm_api/signed_api_ingress.cpp","software_candidate/components/thm_modes/remote_stop_owner.cpp","software_candidate/components/thm_modes/maintenance_intent_owner.cpp","software_candidate/components/thm_safety/maintenance_admission_owner.cpp","software_candidate/components/thm_diagnostics/api_mode_status_owner.cpp","host/components/thm_modes/mock_modes.cpp","host/components/thm_sensor/mock_sensor.cpp","host/components/thm_safety/mock_safety.cpp","host/components/thm_fan/mock_fan.cpp","host/components/thm_heater/mock_heater.cpp","host/components/thm_regulation/mock_regulation.cpp","host/components/thm_output_gate/mock_output_gate.cpp","host/components/thm_diagnostics/mock_diagnostics.cpp","host/components/thm_local_ui/mock_local_ui.cpp","host/components/thm_config/mock_config.cpp","host/components/thm_config/mock_fault_journal.cpp","candidate_sodium/main/sodium_verifier.cpp"}
# The two shared original parser/model headers are staged outside firmware.
# Record their actual input hashes alongside the linked translation units.
offline=root.parent.parent/"tools/offline"
shared_headers={name:digest(offline/name) for name in ("printer_advisory_model.hpp","bounded_json_syntax.hpp")}
found={};stack={};external=0;sdk_count=0;compilers=set();layout_object=None
for c in json.loads((root/"build/compile_commands.json").read_text()):
    p=pathlib.Path(c["file"])
    if not p.is_absolute():p=pathlib.Path(c["directory"])/p
    p=p.resolve()
    if p.is_relative_to(component):external+=1;continue
    if p.is_relative_to(sdk):sdk_count+=1;continue
    assert p.is_relative_to(root.parent),p
    rel=p.relative_to(root.parent).as_posix()
    if rel in {"candidate_signed_exchange/build/project_elf_src_esp32c3.c","candidate_signed_exchange/build/x509_crt_bundle.S"}:continue
    assert rel in expected and rel not in found,rel
    args=c.get("arguments") or shlex.split(c["command"])
    assert [x for x in args if x.startswith("-std=")][-1]=="-std=gnu++23"
    compiler=[x for x in args[:3] if pathlib.Path(x).name=="riscv32-esp-elf-g++"]
    assert len(compiler)==1
    compilers.add(str(pathlib.Path(shutil.which(compiler[0]) or compiler[0]).resolve()))
    found[rel]=digest(p)
    selectors=("CandidatePrinter::view()",) if rel=="candidate_signed_exchange/main/candidate_printer.cpp" else ()
    frame_limits={}
    if rel=="candidate_signed_exchange/main/web_worker_channel.cpp":
        frame_limits={"WebWorkerChannel::submit(":160,"WebWorkerChannel::take(":144}
    if rel=="candidate_signed_exchange/main/web_tcp_worker.cpp":
        frame_limits={"WebTcpWorker::turn()":128,"WebTcpWorker::execute(":160}
    if frame_limits:selectors=tuple(frame_limits)
    stack[rel]=stack_for_command(c,args,(root/"build").resolve(),required_functions=selectors)
    if frame_limits:
        report=stack[rel]
        assert report["dynamic_unbounded"]==0 and report["dynamic_bounded"]==0,report
        assert report["largest_frames"][0]["bytes"]<=192,report
        matched={}
        for name,limit in frame_limits.items():
            records=report["matched_function_records"][name]
            measured=max(f["bytes"] for f in records)
            assert measured<=limit,(name,measured,limit)
            matched[name]={"bytes":measured,"limit":limit}
        print("THERMION_WEB_WORKER_FRAME_BUDGET "+json.dumps({"unit":rel,"frames":matched,"unit_max":report["largest_frames"][0]["bytes"],"scope":"GCC_PER_FUNCTION_STATIC_FRAMES_ONLY"}))
    if rel=="candidate_signed_exchange/main/web_tcp_worker.cpp":
        obj=object_path(c,args,(root/"build").resolve())
        undefined=subprocess.check_output(["riscv32-esp-elf-nm","-u",str(obj)],text=True)
        names={line.split()[-1] for line in undefined.splitlines() if line.strip()}
        assert {"lwip_socket","lwip_accept","lwip_bind","lwip_listen","lwip_recv","lwip_send","lwip_close"}<=names,names
        print("THERMION_WEB_TCP_WORKER_TARGET_OBJECT "+json.dumps({"socket_contracts":sorted(n for n in names if n.startswith("lwip_")),"scope":"COMPILED_OBJECT_ONLY_NOT_EXECUTION"}))
    if rel=="candidate_signed_exchange/main/web_worker_channel.cpp":
        obj=object_path(c,args,(root/"build").resolve())
        undefined=subprocess.check_output(["riscv32-esp-elf-nm","-u",str(obj)],text=True)
        assert all(line.split()[-1] in {"memcpy","memset","memmove"} or re.fullmatch(r"__riscv_(?:save|restore)_\d+",line.split()[-1]) for line in undefined.splitlines() if line.strip()),undefined
        print("THERMION_WEB_WORKER_ATOMIC_OBJECT_NO_EXTERNAL_WAIT_HELPERS "+json.dumps({"undefined":undefined.splitlines(),"scope":"ALIGNED_32BIT_LOAD_STORE_OBJECT_ONLY_NO_RUNTIME_BOUND"}))
    if rel=="candidate_signed_exchange/main/sdk_web_worker_task.cpp":
        obj=object_path(c,args,(root/"build").resolve())
        undefined=subprocess.check_output(["riscv32-esp-elf-nm","-u",str(obj)],text=True)
        names={line.split()[-1] for line in undefined.splitlines() if line.strip()}
        assert {"vTaskDelay","vTaskDelete","uxTaskPriorityGet","uxTaskGetStackHighWaterMark"}<=names and names&{"xTaskCreateStatic","xTaskCreateStaticPinnedToCore"},names
        assert not names&{"xTaskCreate","xTaskCreatePinnedToCore"},names
        storage=subprocess.check_output(["riscv32-esp-elf-nm","-S","-C","--defined-only",str(obj)],text=True)
        def reservation(symbol,types=("b","B")):
            rows=[line.split(maxsplit=3) for line in storage.splitlines() if line.endswith(symbol) and "guard variable for" not in line]
            assert len(rows)==1 and len(rows[0])==4 and rows[0][2] in types,rows
            return int(rows[0][1],16)
        stack_bytes=reservation("target_worker_stack")
        tcb_bytes=reservation("target_worker_tcb")
        assert stack_bytes==4096 and tcb_bytes>0
        domain_bytes=reservation("SdkWebWorkerTask::instance()::domain",("b","B","d","D"))
        print("THERMION_SDK_WEB_TASK_TARGET_OBJECT "+json.dumps({"task_contracts":sorted(n for n in names if "Task" in n),"static_stack_bytes":stack_bytes,"static_tcb_bytes":tcb_bytes,"static_channel_domain_bytes":domain_bytes,"total_reserved_object_bytes":stack_bytes+tcb_bytes+domain_bytes,"dynamic_task_create":False,"scope":"COMPILED_OBJECT_ONLY_NO_TARGET_TASK_ADMISSION"}))
    if rel=="candidate_signed_exchange/main/entry.cpp":
        layout_object=object_path(c,args,(root/"build").resolve())
assert set(found)==expected and set(stack)==expected and external and sdk_count
elf=root/"build/thm_candidate_signed_exchange.elf"
symbols=subprocess.check_output(["riscv32-esp-elf-nm","-C","--defined-only",str(elf)],text=True)
for name in ("candidate_signed_fixture()","ApiSignatureGrant::authorize(","SignedApiIngress::handle(","SignedHttpSocketOwner::step(","ApiEofSocketIngress::step(","crypto_sign_verify_detached","crypto_core_ed25519_is_valid_point","lwip_recv","lwip_send","SignedHttpExchange::step(","OwnedLoopbackExchange::step(","lwip_close","lwip_socket","lwip_bind","lwip_listen","lwip_accept","LoopbackListener::open(","LoopbackListener::accept_once(","decode_unverified_http_reply(","SignedReplyVerifier::finish(","write_reply_transcript(","write_web_ui_proof(","decode_api_request_fields(","SignedReplyServer::handle(","SignedReplyServer::handle_wire(","decode_challenge_request(","finish_challenge_reply(","ChallengeClient::begin(","ChallengeClient::finish(","LoopbackConnector::begin(","LoopbackConnector::step(","LoopbackConnector::take(","lwip_connect","lwip_poll","LocalClientExchange::begin(","LocalClientExchange::begin_issued(","LocalClientExchange::step(","LocalClientExchange::cancel(","ChallengeTcp::start_connected_client(","ChallengeTcp::begin_client(","ChallengeTcp::begin_server(","ChallengeTcp::step(","PlatformIssuedRuntime::open_until(","PlatformIssuedRuntime::begin_for(","PlatformIssuedRuntime::step(","PlatformIssuedRuntime::poll_idle(","LocalIssuedRuntime::open(","LocalIssuedRuntime::begin(","LocalIssuedRuntime::step(","LocalIssuedRuntime::poll_idle(","LocalIssuedRuntime::stop(","LocalIssuedService::begin(","LocalIssuedService::step(","LocalIssuedService::cancel(","LocalIssuedExchange::begin(","LocalIssuedExchange::step(","LocalIssuedExchange::cancel(","ChallengeListener::reserve(","ChallengeListener::reserve_issued(","ChallengeListener::poll_reserved(","ChallengeListener::open(","ChallengeListener::accept_once(","ChallengeListener::step(","lwip_shutdown","PlatformEntropy::fill(","PlatformEntropy::observe_lease(","platform_monotonic_tick()","esp_timer_get_time","StationNetworkEvents::consume(","StationEventQueue::enqueue(","StationEventQueue::current(","SdkStationEvents::attach_default(","SdkStationEvents::arm_trial(","SdkStationEvents::trial_evidence(","SdkStationTrialWitness::port(","LeasedOtaStager::stage(","LeasedOtaStager::select(","LeasedOtaStager::selection_port(","ConfiguredUpdateOwner::selection_ready(","SdkOtaStager::stage(","SdkOtaStager::select(","inspect_sdk_ota_recovery(","BootConfirmationOwner::confirm(","BootConfirmationOwner::reject(","BootConfirmationOwner::retire(","SdkBootConfirmation::retire(","SdkOtaArchiveReceiver::import_wire(","SdkOtaArchiveReceiver::retire(","NvsOtaSelectionJournal::retire_confirmed(","SdkBootConfirmation::reject(","SdkBootObserver::rollback_target(","esp_ota_mark_app_invalid_rollback","SdkBootConfirmation::confirm(","esp_ota_mark_app_valid_cancel_rollback","NvsOtaSelectionJournal::historical(","NvsOtaSelectionJournal::admit_staging(","NvsOtaSelectionJournal::prepare(","NvsOtaSelectionJournal::complete(","esp_ota_set_boot_partition","esp_ota_begin","esp_ota_write","esp_ota_end","esp_ota_abort","ConfiguredUpdateOwner::cancel(","NvsBootRuntime::reserve(","NvsBootRuntime::witness(","NvsManifestWriter::commit(","NvsInstalledManifest::open_existing(","NvsInstalledManifest::source(","SdkBootObserver::sample(","SdkBootObserver::source(","SdkBootObserver::target_port(","SdkBootObserver::inspect_target(","esp_partition_find","esp_partition_next","esp_flash_get_size","esp_flash_get_physical_size","esp_ota_get_running_partition","esp_ota_get_boot_partition","esp_ota_get_app_partition_count","esp_ota_get_state_partition","esp_efuse_read_field_bit","esp_efuse_is_flash_encryption_enabled","esp_partition_get_sha256","esp_partition_read","esp_ota_check_rollback_is_possible","SdkStationApplication::bind_existing(","SdkStationApplication::begin_shutdown(","SdkStationApplication::begin_recovery_shutdown(","CandidateApplication::prepare_network_recovery(","SdkStationLifecycle::prepare(","SdkStationLifecycle::request_start(","SdkStationLifecycle::poll_start(","SdkStationLifecycle::begin_teardown(","SdkStationLifecycle::poll_teardown(","SdkStationLifecycle::confirm_producers(","SdkWifiStopProbe::request(","SdkWifiStopProbe::poll(","SdkWifiDrainProbe::begin(","SdkWifiDrainProbe::poll(","SdkWifiDrainProbe::close(","esp_wifi_stop","esp_netif_dhcpc_get_status","esp_event_post","SdkWifiBootPreparation::prepare(","SdkWifiStartProbe::request(","SdkWifiStartProbe::poll(","esp_wifi_init","esp_wifi_start","esp_netif_init","esp_event_loop_create_default","StationEventQueue::arm_trial(","StationEventQueue::trial_evidence(","SdkStationEvents::detach_default(","SdkStationEvents::dispatch(","SdkStationEvents::consume(","esp_event_handler_instance_register","esp_event_handler_instance_unregister","PeerProvisionOwner::install(","PeerProvisionOwner::install_package(","PeerProvisionOwner::issue_local_request(","PeerProvisionOwner::issue_bound_request(","encode_peer_provision(","StationCredentialSlot::provision(","StationCredentialSlot::port(","StationTrialDriver::port(","StationTrialDriver::stage(","StationTrialDriver::finish(","StationTrialDriver::abort(","sdk_station_radio()","esp_wifi_set_storage","esp_wifi_set_config","esp_wifi_connect","esp_wifi_disconnect","NvsWifiProfileBackend::open_existing(","NvsWifiProfileBackend::backend(","NvsWifiProfileBackend::stage(","NvsWifiProfileBackend::commit(","NvsWifiProfileBackend::abort(","NvsLocalStorage::open_existing(","NvsLocalStorage::preferences(","NvsLocalStorage::faults(","NvsLocalStorage::replace_config(","NvsLocalStorage::replace_fault(","NvsCheckpoint::NvsCheckpoint(","NvsProvisionJournal::open_existing(","NvsProvisionJournal::close(","NvsProvisionJournal::port(","NvsProvisionAuthority::open_existing(","NvsProvisionAuthority::authority(","NvsProvisionAuthority::checkpoint_generation(","NvsProvisionAuthority::close(","CandidateApplication::open_existing(","CandidateApplication::start(","CandidateApplication::step(","CandidateApplication::close(","CandidateApplication::select_printer(","CandidateApplication::begin_printer(","CandidateApplication::submit_printer(","CandidateApplication::printer_view(","CandidateApplication::inspect_update(","CandidateApplication::maintenance_preflight(","MaintenanceIntentOwner::request(","MaintenanceAdmissionOwner::check(","CandidateApplication::begin_wifi_setup(","CandidateApplication::begin_local_wifi_setup(","CandidateApplication::confirm_wifi_setup(","CandidateApplication::poll_wifi_setup(","CandidateApplication::cancel_wifi_setup(","WifiSetupOwner::start(","WifiSetupOwner::confirm(","WifiSetupOwner::cancel(","WifiSetupOwner::poll(","SignedImageVerifier::current(","candidate_update_fixture()","MaintenanceConfigOwner::compatible(","BootEvidenceOwner::current(","FlashLeaseOwner::acquire(","FlashCompletionWitness::port(","UpdateLeaseSession::begin(","MaintenanceSession::begin(","UpdateRequestOwner::request(","ConfiguredUpdateOwner::request(","ConfiguredUpdateOwner::complete(","ConfiguredUpdateOwner::observe(","crypto_hash_sha256","SdkLocalTls::begin(","SdkLocalTls::step(","SdkLocalTls::begin_status_until(","SdkLocalTls::step_status(","CandidatePrinter::begin_tls_local(","CandidateApplication::begin_local_printer_tls(","CandidateApplication::begin_lan_printer_tls(","CandidateApplication::start_periodic_printer(","CandidateApplication::poll_periodic_printer(","CandidateApplication::next_printer_poll_tick(","CandidatePrinter::begin_tls_lan(","SdkLocalTls::begin_lan_status_until(","SdkLocalTls::begin_query(","SdkLocalTls::step_query(","SdkLocalTls::take_query(","SdkLocalTls::take_query_into(","mbedtls_ssl_read","mbedtls_ssl_write","esp_tls_conn_new_async","esp_tls_conn_destroy","esp_tls_get_ssl_context","mbedtls_ssl_get_verify_result","CandidatePrinter::select(","CandidatePrinter::begin_http(","CandidatePrinter::step_http(","CandidateApplication::begin_printer_http(","CandidateApplication::begin_local_printer_http(","CandidateApplication::step_printer_http(","PrinterHttpExchange::begin(","PrinterHttpExchange::step(","PrinterHttpExchange::take_into(","CandidatePrinter::begin(","CandidatePrinter::submit(","CandidatePrinter::view(","BambuReportOwner::ingest(","MoonrakerOwner::ingest(","PrusaLinkOwner::ingest(","SnapmakerStatusOwner::ingest(","CandidateApplication::local_stop(","CandidateApplication::local_display(","CandidateApplication::reload_preferences(","CandidateApplication::update_preferences(","CandidateApplication::restore_fault_history(","CandidateApplication::record_fault_history(","MockConfig::reload(","MockConfig::update(","MockFaultJournal::reload(","MockFaultJournal::record(","MockFaultJournal::restore_for_boot(","MockDiagnostics::record(","MockDiagnostics::snapshot(","MockLocalUi::stop(","MockLocalUi::project(","MockSensor::snapshot(","MockSafety::evaluate(","MockOutputGate::observe(","MockRegulationBoundary::evaluate(","MockHeater::evaluate(","MockFan::evaluate(","DurableLocalService::open_existing(","DurableLocalService::generation(","DurableLocalService::install_package(","DurableLocalService::revoke(","DurableLocalService::start(","DurableLocalService::begin_for(","DurableLocalService::step(","DurableLocalService::poll_idle(","DurableLocalService::close(","nvs_open_from_partition","nvs_close","BlobCheckpoint::replace(","AnchoredCheckpoint::replace(","checkpoint_anchor(","checkpoint_digest(","nvs_get_blob","nvs_set_blob","nvs_commit","esp_fill_random","crypto_sign_detached","sodium_memzero","app_main"):
    assert name in symbols,name
config=(root/"sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$",config,re.M)
assert re.search(r"^CONFIG_MBEDTLS_HAVE_TIME_DATE=y$",config,re.M), "TLS certificate date checks disabled"
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$',config,re.M)
size=subprocess.check_output(["riscv32-esp-elf-size","-A",str(elf)],text=True)
sections={}
for line in size.splitlines():
    m=re.match(r"^\s*(\.[\w.]+)\s+(\d+)\s+\d+\s*$",line)
    if m:sections[m[1]]=int(m[2])
assert sections
assert ".thm_layout_evidence" not in sections and ".thm_printer_layout" not in sections, "layout instrumentation leaked into linked ELF"
assert layout_object is not None
with tempfile.TemporaryDirectory() as tmp:
    raw=pathlib.Path(tmp)/"layout.bin"
    copied=pathlib.Path(tmp)/"entry.copy.o"
    subprocess.run(["riscv32-esp-elf-objcopy","--dump-section",f".thm_layout_evidence={raw}",str(layout_object),str(copied)],check=True)
    layouts=parse_layout_evidence(raw.read_bytes())
    # Read the actual target object, never a host sizeof estimate.
    import struct
    printer_raw=pathlib.Path(tmp)/"printer-layout.bin"
    printer_copy=pathlib.Path(tmp)/"printer-entry.copy.o"
    subprocess.run(["riscv32-esp-elf-objcopy","--dump-section",f".thm_printer_layout={printer_raw}",str(layout_object),str(printer_copy)],check=True)
    magic,version,current,previous,exchange,owner,application,tls,http_storage=struct.unpack("<9I",printer_raw.read_bytes())
    assert magic==0x54484d50 and version==2 and 0<current<previous<=exchange<=owner<=application
    assert max(exchange,tls)<=http_storage<exchange+tls
    printer_layout={"scope":"SAME_ABI_OBJECT_STORAGE_ONLY","transport_bytes":current,"previous_transport_bytes":previous,
                    "transport_savings_bytes":previous-current,"exchange_bytes":exchange,"printer_owner_bytes":owner,
                    "application_bytes":application,"tls_owner_bytes":tls,"http_storage_bytes":http_storage,
                    "http_storage_savings_vs_two_owners_bytes":exchange+tls-http_storage,"runtime_executed":False}
    print("THERMION_SIGNED_EXCHANGE_PRINTER_LAYOUT "+json.dumps(printer_layout,sort_keys=True))
layouts["object_sha256"]=digest(layout_object)
print("THERMION_SIGNED_EXCHANGE_TARGET_LAYOUT "+json.dumps(layouts,sort_keys=True))
print("THERMION_SIGNED_EXCHANGE_TARGET_LINK "+json.dumps({"scope":"ISOLATED_SIGNED_EXCHANGE_LINK_ONLY","component_version":dep["version"],"component_hash":dep["component_hash"],"dependency_lock_sha256":digest(root/"dependencies.lock"),"component_tree_sha256":tree_hash,"component_files":len(inventory),"license_hashes":license_files,"first_party":found,"shared_header_sha256":shared_headers,"update_simulator_header_sha256":digest(root.parent/"software_candidate/components/thm_update/include/thm/simulated_update_executor.hpp"),"dependency_units":external,"sdk_units":sdk_count,"elf_sha256":digest(elf),"elf_bytes":elf.stat().st_size,"section_bytes":sections,"runtime_executed":False,"authentication_admitted":False,"physical_operation_authorized":False},sort_keys=True))

print("THERMION_SIGNED_EXCHANGE_STACK "+json.dumps({"scope":"FIRST_PARTY_GCC_FUNCTION_FRAMES_ONLY","units":stack,"call_chain_bound":False,"runtime_executed":False},sort_keys=True))


baseline=json.loads((root/"resource_baseline_rev377.json").read_text())
assert len(compilers)==1,compilers
compiler=next(iter(compilers))
release=[part for part in pathlib.Path(compiler).parts if re.fullmatch(r"esp-[0-9.]+_[0-9]{8}",part)]
assert len(release)==1,compiler
assert re.search(r"^CONFIG_COMPILER_OPTIMIZATION_SIZE=y$",config,re.M)
environment={
    "sdk_commit":subprocess.check_output(["git","-C",str(sdk),"rev-parse","HEAD"],text=True).strip(),
    "compiler_version":subprocess.check_output([compiler,"-dumpfullversion"],text=True).strip(),
    "toolchain_release":release[0],
    "target":"esp32c3","libc":"picolibc","optimization":"size",
}
verified=verify_resource_environment(baseline,environment)
comparison=compare_resources(baseline,sections,stack,tree_hash)
comparison["verified_environment"]=verified
comparison["current_sdkconfig_sha256"]=digest(root/"sdkconfig")
comparison["current_compile_commands_sha256"]=digest(root/"build/compile_commands.json")
print("THERMION_SIGNED_EXCHANGE_RESOURCE_DELTA "+json.dumps(comparison,sort_keys=True))

# Recent measured anchor complements the long-term Rev377 comparison.
# Do not silently accept first-party unbounded dynamic frames; growth in
# otherwise bounded resources is review evidence, not a hard product budget.
recent=json.loads((root/"resource_baseline_rev398.json").read_text())
regression=resource_regression_report(recent,sections,stack,tree_hash,environment)
print("THERMION_SIGNED_EXCHANGE_RESOURCE_REGRESSION "+json.dumps(regression,sort_keys=True))
