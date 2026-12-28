#include "signed_http_exchange.hpp"
#include "owned_loopback_exchange.hpp"
#include "loopback_listener.hpp"
#include "unverified_http_reply.hpp"
#include "signed_reply_verifier.hpp"
#include "signed_reply_server.hpp"
#include "challenge_client.hpp"
#include "layout_evidence.hpp"
#include "challenge_tcp.hpp"
#include "challenge_listener.hpp"
#include "platform_entropy.hpp"
#include "platform_clock.hpp"
#include "station_network_events.hpp"
#include "sdk_local_tls.hpp"
#include "peer_provision.hpp"
#include "blob_checkpoint.hpp"
#include "durable_local_service.hpp"
#include "candidate_application.hpp"
#include "nvs_local_storage.hpp"
#include "nvs_wifi_profile.hpp"
#include "station_trial_driver.hpp"
#include "sealed_wifi_credentials.hpp"
#include "nvs_printer_trust.hpp"
#include "wifi_device_key.hpp"
#include "station_lifecycle.hpp"
#include "sdk_station_application.hpp"
#include "network_owner_loop.hpp"
#include "sdk_network_owner_loop.hpp"
#include "sdk_boot_observation.hpp"
#include "signed_boot_attestation.hpp"
#include "nvs_installed_manifest.hpp"
#include "nvs_boot_runtime.hpp"
#include "nvs_ota_selection_journal.hpp"
#include "boot_confirmation.hpp"
#include "signed_ota_archive.hpp"
#include "thm/network_status_owner.hpp"
#include "thm/api_credential_owner.hpp"
#include <cstdlib>
int candidate_signed_fixture() noexcept;
int candidate_update_fixture() noexcept;
namespace {
using namespace thm::candidate;
using namespace thm::qualification;
// These independent qualification cases must not reserve their object
// storage concurrently. Explicit non-inlining keeps per-case compiler
// frames independently observable even in the size-optimized target.
#ifdef ESP_PLATFORM
template<class T> concept RawSdkRetirement = requires(T& x,BootRetirementAuthority a) {
    x.retire(a,1000000,true);
};
static_assert(!RawSdkRetirement<SdkBootConfirmation>);
[[gnu::noinline]] int sdk_tls_case() noexcept {
    // Link qualification only. Missing network/time authority must
    // refuse before SDK allocation or any connection.
    SdkLocalTls tls({},{});
    LanTlsTrustOwner trust;
    std::array<unsigned char,32> digest{};digest[0]=1;
    const LanTlsEndpoint endpoint{0xc0a80102,0xc0a80103,1,{"st0"}};
    const SessionToken token{TransportLane::http,{1,1},1,1};
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,1000000);
    if(!deadline||!trust.provision(endpoint,token,ReadOnlyQuery::prusalink_status,"thermion.test",digest,*now,*deadline,true))return 27;
    const LanTlsAdmission request{endpoint,token,ReadOnlyQuery::prusalink_status,"thermion.test",digest,*deadline};
    const auto port=trust.port();
    if(!port.claim(port.context,request,*now)||!port.check(port.context,request,*now))return 27;
    port.finish(port.context,request,true);
    if(!trust.retired()||port.claim(port.context,request,*now))return 27;
    const PrinterTrustProfile disabled{17,0};
    const auto encoded=encode_printer_trust(disabled);
    if(decode_printer_trust(encoded)!=disabled||!printer_trust_anchor(disabled))return 27;
    NvsPrinterTrustAuthority durable(17,{});
    if(durable.issue(token,1000000,true)||NvsPrinterTrustStore::load(17,{})||
       NvsPrinterTrustStore::replace(disabled,disabled,{},1000000,false)!=PrinterTrustCommit::refused)return 27;
    std::array<unsigned char,1> invalid_ca{0};
    if(tls.begin(1,"thermion.test",invalid_ca,{1,1},1000000,true)||
       tls.step()!=SdkTlsProgress::refused||
       tls.begin_query(ReadOnlyQuery::prusalink_status,{TransportLane::http,{1,1},1,1})||
       tls.step_query()!=SdkTlsQueryProgress::refused||tls.take_query())return 27;
    tls.close();return 0;
}
[[gnu::noinline]] int station_application_case() noexcept {
    NvsInstalledManifest installed;
    const auto source=installed.source();
    if(installed.open_existing(false)||source.read(source.context,BootSlot::a))return 26;
    NvsBootRuntime runtime(17);
    if(runtime.reserve(1,false)||runtime.generation())return 26;
    SignedBootAttestation authority({},source,runtime.witness());
    if(bind_boot_observation({},authority.port()))return 26;
    SdkBootObserver boot(authority.port());
    BootEvidenceOwner boot_owner(boot.source());
    NvsOtaSelectionJournal history;
    SdkBootConfirmation confirm(history,boot,{});
    NvsOtaArchiveSource archive_source;
    SdkOtaArchiveReceiver archive_cache(confirm,0,{});
    if(archive_cache.import({},{},{},1000000,false)!=ManifestCommit::refused||
       archive_cache.import_wire({},{},{},1000000,true)!=ManifestCommit::refused)return 26;
    SignedOtaArchive archive(0,{},archive_source.port(),{});
    const auto archive_port=archive.port();
    if(archive_port.check(archive_port.context,{},0))return 26;
    if(confirm.confirm({},1000000,false)!=BootConfirmationResult::refused||
       confirm.reject({},1000000,false)!=BootRollbackResult::refused||
       archive_cache.retire({},1000000,false)!=BootRetirementResult::refused||
       archive_cache.retire({},1000000,true)!=BootRetirementResult::refused)return 26;
    if(inspect_sdk_ota_recovery(history,boot,{},1000000,false).phase!=OtaRecoveryPhase::unavailable)return 26;
    if(boot.sample(1000000,false)||boot_owner.current(platform_monotonic_tick())||
       boot.target_port().compatible({}))return 26;
    SdkStationLifecycle lifecycle(1000000,station_task_wake(xTaskGetCurrentTaskHandle()));
    SdkStationApplication binding(lifecycle);
    NetworkOwnerLoop loop(binding,1000,5000);
    const auto first=loop.dispatch();
    if(first.state!=NetworkLoopState::serviced||!first.turn||
       first.turn->wifi!=WifiConnectionState::unavailable||first.wake||
       loop.dispatch().state!=NetworkLoopState::waiting||
       loop.local_stop()!=thm::LocalStopStatus::unavailable||
       loop.dispatch().state!=NetworkLoopState::serviced)return 26;
    if(binding.begin_recovery_shutdown(1,1000000,true,true,true)!=thm::WifiTeardownPhase::failed||
       lifecycle.teardown_phase()!=thm::WifiTeardownPhase::fresh||
       binding.poll_network_turn().wifi!=WifiConnectionState::unavailable||
       binding.bind_existing({},false)||binding.application()||binding.network().context||
       binding.bind_existing({},true)||binding.application()||binding.network().context||
       binding.poll_network_turn().wifi!=WifiConnectionState::closed||
       binding.begin_shutdown(1,1000000,false,false)!=thm::WifiTeardownPhase::failed||
       lifecycle.teardown_phase()!=thm::WifiTeardownPhase::fresh||
       binding.bind_existing({},true))return 26;
    binding.close();
    // Link-only exercise of the actual task wait/STOP composition, with
    // an unbound/closed application; never wait indefinitely in fixture.
    SdkNetworkOwnerLoop sdk_loop(binding,xTaskGetCurrentTaskHandle(),1000,5000);
    const auto sdk_first=sdk_loop.advance();
    if(sdk_first.stop||!sdk_first.network.turn||
       sdk_first.network.turn->wifi!=WifiConnectionState::closed||
       !signal_owner_stop(xTaskGetCurrentTaskHandle()))return 26;
    const auto sdk_stop=sdk_loop.advance();
    if(sdk_stop.stop!=thm::LocalStopStatus::unavailable||sdk_stop.network.turn||
       sdk_loop.advance().network.state!=NetworkLoopState::serviced||
       !signal_owner_display(xTaskGetCurrentTaskHandle()))return 26;
    const auto sdk_display=sdk_loop.advance();
    if(!sdk_display.display||sdk_display.display->enabled||sdk_display.stop||
       sdk_display.network.turn)return 26;
    return 0;
}
[[gnu::noinline]] int station_trust_case(bool partial) noexcept {
    // Independent non-inlined frame: never reserve two application roots
    // concurrently in the isolated target link fixture.
    SdkStationLifecycle lifecycle(1000000);
    LanTlsTrustOwner trust;
    SdkStationApplicationConfig with_trust{};
    with_trust.status_age=1000000;
    with_trust.diagnostic_session=1;
    with_trust.approval={&trust,[](void*,WifiSetupAction,WifiSetupRequest const&,NetworkTick) noexcept {
        return false;
    }};
    with_trust.maximum_setup_duration=1000000;
    with_trust.maximum_trial_age=1000000;
    with_trust.printer_tls_trust=trust.port();
    if(partial)with_trust.printer_tls_trust.finish=nullptr;
    // Other mandatory configuration fields are valid, so a partial port
    // is refused by its own guard. A complete port cannot admit an
    // unprepared lifecycle. Neither path calls a physical radio operation.
    SdkStationApplication unadmitted(lifecycle);
    if(unadmitted.bind_existing(with_trust,true)||unadmitted.application()||
       unadmitted.network().context||
       lifecycle.teardown_phase()!=thm::WifiTeardownPhase::fresh||
       unadmitted.bind_existing(with_trust,true))return 26;
    unadmitted.close();return 0;
}
[[gnu::noinline]] int durable_service_case() noexcept {
    NvsLocalStorage local(17);
    // No local credential input or qualified attempt witness in this fixture.
    // Construct the real SDK port but never execute a radio operation.
    StationCredentialSlot credential;
    // Link-only fixture; absent release authority denies before HMAC or eFuse access.
    SdkWifiHmacRoot hmac(6);
    NvsWifiProfileAuthority selected_profile(17,{},{});
    WifiDeviceKeyOwner device_key(17,hmac.port(),selected_profile.key());
    const auto key_source=device_key.source();
    WifiDeviceKey denied_key{};
    if(key_source.resolve(key_source.context,17,{1,2},1000000,denied_key))return 25;
    BoundSealedWifiWriter sealed(key_source,{},selected_profile.flash());
    if(credential.provision(0,{},{},0,false)||
       sealed.commit({},{1,2},{},{},{},1000000,false)!=SealedWifiCommit::refused||
       sealed.recover({1,2},{},{},1000000,false)!=SealedWifiCommit::refused)return 25;
    SdkStationLifecycle lifecycle(1000000);
    if(lifecycle.prepare(false)||lifecycle.events()||
       lifecycle.request_start(1000000,false,false,false)!=thm::WifiStartPhase::failed||
       lifecycle.poll_start()!=thm::WifiStartPhase::failed||
       lifecycle.begin_teardown(1,1000000,false,false)!=thm::WifiTeardownPhase::failed||
       lifecycle.poll_teardown()!=thm::WifiTeardownPhase::failed||
       lifecycle.confirm_producers(nullptr,nullptr)!=thm::WifiTeardownPhase::failed)return 25;
    lifecycle.cancel_teardown();
    SdkStationEvents station(nullptr,1000000);
    SdkStationTrialWitness witness(station,lifecycle.witness());
    StationTrialDriver trial(credential.port(),sdk_station_radio(),witness.port());
    NvsWifiProfileBackend profile(trial.port());
    if(profile.open_existing(false))return 25;
    // Approval absent: no namespace access in this non-actuating fixture.
    if(local.open_existing(false))return 25;
    CandidateApplication service({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},1000000,1,
        {local.preferences(),local.faults(),17},{},{profile.backend(),{},station.port(),1000000,0,&credential});
    // No actual NVS namespace, anchor, network or physical operation in
    // the link qualification. Retain the application boundary entry points.
    if(service.open_existing({}, {}, {}, {}, {})||service.generation()||
       service.install_package({},0,true)||service.revoke(0,true)||
       service.start(station.port(),5,5,{},{})||
       service.begin_for(ApiOperation::status,0,5,true)||service.step().claim||
       service.poll_idle())return 25;
    if(service.reload_preferences().confirmed||
       service.update_preferences({1,{true,1},true}).accepted||
       !service.restore_fault_history().unresolved||
       service.record_fault_history(true).persistence_requested||
       service.local_stop()!=thm::LocalStopStatus::delivered_mock)return 25;
    const auto display=service.local_display();
    const auto dashboard=service.local_dashboard();
    if(display.heater_applied()||display.fan_rotation()||dashboard.enabled||
       dashboard.wifi!=WifiConnectionState::unavailable||dashboard.printer.provider||
       dashboard.printer.activity||dashboard.printer.progress_permille)return 25;
    if(service.begin_local_wifi_setup(1,1,2,5,{},{},false)!=WifiSetupResult::refused||
       service.begin_stored_wifi_restore(1,1,2,5,false)!=WifiSetupResult::refused||
       service.begin_selected_wifi_restore(1,5,false)!=WifiSetupResult::refused||
       service.wifi_connection_state()!=WifiConnectionState::unconfigured||
       service.inspect_wifi_restore(true)!=WifiRestoreRecordState::refused||
       service.begin_wifi_setup(1,1,2,5,true)!=WifiSetupResult::refused||
       service.confirm_wifi_setup(1,true)!=WifiSetupResult::refused||
       service.poll_wifi_setup()!=WifiSetupResult::refused||
       service.cancel_wifi_setup(1)!=WifiSetupResult::refused||
       service.select_printer({}, {})||
       service.begin_printer({1,1},1,5)||
       service.submit_printer({TransportLane::http,{1,1},1,1},{},5)||
       service.begin_printer_http(OwnedStream{}, {TransportLane::http,{1,1},1,1},5)||
       service.begin_printer_http(OwnedStream{}, {TransportLane::http,{1,1},1,1},5,"invalid")||
       service.begin_local_printer_http(0,{TransportLane::http,{1,1},1,1},5,true)||
       service.begin_local_printer_http(1,{TransportLane::http,{1,1},1,1},5,true,"invalid")||
#ifdef ESP_PLATFORM
       service.begin_local_printer_tls(1,"thermion.test",std::span<unsigned char const>{},{},
          {TransportLane::http,{1,1},1,1},5,true)||
       service.begin_lan_printer_tls({0xc0a80102,0xc0a80103,1,{"st0"}},"thermion.test",{}, {},
          {TransportLane::http,{1,1},1,1},5,true)||
       service.poll_periodic_printer()!=PeriodicPrinterProgress::refused||service.next_printer_poll_tick()||
#endif
       service.step_printer_http()!=PrinterHttpProgress::refused||
       service.printer_view().network||service.inspect_update({},true))return 25;
    NvsPrinterTrustAuthority periodic_authority(17,{});
    if(service.start_periodic_printer(periodic_authority,{},"thermion.test",{}, {},
       {TransportLane::http,{1,1},1,1},750000,5000000,2,true))return 25;
    const auto preflight=service.maintenance_preflight({},true);
    if(preflight.image_verified||preflight.mode_ready||preflight.safety_clear||preflight.physical_backend_admitted||preflight.ota_target_compatible)return 25;
    service.stop();service.close();local.close();profile.close();
    return service.running()?25:0;
}
#endif
[[gnu::noinline]] int raw_exchange_cases(NetworkStatusOwner& wifi,ApiCredentialOwner& store,thm::MockModes& modes) noexcept {
    {
        SignedHttpExchange exchange(wifi.port(),store.port(),{},modes,5);
        if(exchange.begin(-1,{TransportLane::http,{1,1},1,1},5,0)||
           exchange.step(0)!=ExchangeProgress::closed_without_reply||exchange.cancel())return 1;
    }
    {
        OwnedLoopbackExchange owned(wifi.port(),store.port(),{},modes,5);
        if(owned.begin(OwnedStream{}, {TransportLane::http,{1,1},1,1},5,0)||
           owned.step(0)!=ExchangeProgress::closed_without_reply||owned.cancel())return 2;
    }
    {
        LoopbackListener listener(wifi.port(),store.port(),{},modes,5);
        // No addressed identity: refuses before creating any socket.
        if(listener.open(5,0)||listener.port()||
           listener.accept_once({TransportLane::http,{1,1},1,1},5,0)!=LocalAccept::retired)return 3;
        listener.stop();
    }
    if(decode_unverified_http_reply({},ApiOperation::status,true))return 4;
    return 0;
}
[[gnu::noinline]] int raw_challenge_cases(NetworkStatusOwner& wifi,ApiCredentialOwner& store,thm::MockModes& modes) noexcept {
    {
        SignedReplyVerifier verifier({}, {}, {},5,0);
        if(verifier.finish({}, {},true,0))return 5;
        SignedReplyServer server(wifi.port(),store.port(),{},modes,5,{});
        if(server.public_key()||server.handle({}, {},0))return 6;
        if(server.handle_wire({}, {},true,0)||decode_challenge_request({}, {},true)||
           finish_challenge_reply(verifier,{},true,0))return 7;
    }
    {
        ChallengeClient client(store.port(),{}, {},{});
        if(client.begin({},5,0)||client.finish({},true,0)||client.cancel(0))return 8;
        LoopbackConnector connector;
        if(connector.begin(0,5,0)||connector.step(0)!=LoopbackConnectProgress::refused||
           connector.take(0))return 16;
        connector.cancel();
        ChallengeTcp client_tcp(client);
        if(client_tcp.start_connected_client(connector,{},5,0)!=ConnectedClientStart::refused||
           client_tcp.begin_client(OwnedStream{}, {},5,0)||client_tcp.step(0).claim)return 9;
        client_tcp.cancel(0);
        LocalClientExchange local(client);
        if(local.begin(0,{},5,0)||local.step(0).claim)return 17;
        local.cancel(0);
    }
    {
        SignedReplyServer server(wifi.port(),store.port(),{},modes,5,{});
        ChallengeTcp server_tcp(server);
        if(server_tcp.begin_server(OwnedStream{}, {},5,0)||server_tcp.step(0).claim)return 9;
        server_tcp.cancel(0);
    }
    {
        ChallengeListener listener(wifi.port(),store.port(),{},modes,5,{});
        if(listener.open(5,0)||listener.port()||
           listener.accept_once({},5,0)!=ChallengeAccept::retired||
           listener.step(0).claim||listener.reserve({},5,0)||listener.poll_reserved(0).claim)return 10;
        listener.stop();
    }
    return 0;
}
[[gnu::noinline]] int provision_cases(NetworkStatusOwner& wifi,thm::MockModes& modes) noexcept {
#ifdef ESP_PLATFORM
    {
        // Retain the real SDK clock adapter in the target link. This
        // qualification image is not executed by CI.
        auto tick=platform_monotonic_tick();
        if(!platform_deadline(tick,1000000))return 21;
        SdkStationEvents station(nullptr,1000000);
        // Missing station: no SDK registration or physical operation.
        auto station_port=station.port();
        if(station_port.current(tick)||station.attach_default()||station.registered()||
           station_port.current(tick)||!station.detach_default()||
           station.attach_default()||station_port.current(tick))return 22;
        // Link fixture intentionally never grants a physical entropy lease.
        PlatformEntropy entropy;
        auto entropy_port=entropy.port();ChallengeEntropy sample{};
        if(entropy_port.fill(entropy_port.context,sample))return 11;
    }
#endif
    {
        PeerProvisionOwner provisioning({},{});
        if(provisioning.install_package({},0,0,true)||provisioning.install({}, {},0,0,true)||
           provisioning.revoke(0,0,true)||provisioning.port().current()||
           provisioning.issue_local_request(ApiOperation::status,0,5,0,true))return 12;
        {
            SignedReplyServer server(wifi.port(),provisioning,{},modes,5,{});
            if(server.public_key())return 13;
        }
        {
            ChallengeClient client(provisioning,{},{});
            if(client.begin({},5,0))return 13;
            LocalClientExchange exchange(client);
            if(auto issued=provisioning.issue_bound_request(ApiOperation::status,0,5,0,true)){
                // Invalid provisioning must never issue a request. Retain
                // these entry points in the target link qualification.
                if(exchange.begin_issued(1,*issued,5,0))return 18;
                ChallengeListener listener(wifi.port(),provisioning,{},modes,5,{});
                if(listener.reserve_issued(*issued,5,0))return 18;
                LocalIssuedExchange paired(client,listener);
                if(paired.begin(*issued,5,0,5,0)||paired.step(0,0).claim)return 19;
                paired.cancel(0);
                return 18;
            }
        }
        {
            ChallengeListener listener(wifi.port(),provisioning,{},modes,5,{});
            if(listener.open(5,0)||listener.port())return 13;
        }
        {
#ifdef ESP_PLATFORM
            // Actual SDK service composition: no raw fixture port fallback.
            // Null station intentionally refuses attachment and authority.
            SdkStationEvents station(nullptr,1000000);
            if(station.attach_default())return 22;
            PlatformIssuedRuntime runtime(provisioning,station.port(),{},modes,5,{},{});
#else
            PlatformIssuedRuntime runtime(provisioning,wifi.port(),{},modes,5,{},{});
#endif
            if(runtime.open_until(5)||runtime.begin_for(ApiOperation::status,0,5,true)||
               runtime.step().claim||runtime.poll_idle())return 20;
            runtime.stop();
#ifdef ESP_PLATFORM
            if(!station.detach_default())return 22;
#endif
        }
        {
            // Existing standalone service cancel stays linked for the
            // explicit fixture API; no live authority or socket exists.
            ChallengeClient client(provisioning,{},{});
            ChallengeListener listener(wifi.port(),provisioning,{},modes,5,{});
            LocalIssuedService service(client,listener);
            service.cancel(0);
        }
    }
#ifdef ESP_PLATFORM
    {
        // Invalid handle only: no flash reads, writes, initialization or erasure.
        NvsCheckpoint nvs(0);
        auto checkpoint=nvs.test_port();
        if(checkpoint.load(checkpoint.context))return 14;
        // Actual SDK journal admission is linked, not executed by CI.
        // Empty labels and absent anchor must refuse before any NVS open.
        NvsProvisionJournal journal;
        auto durable=journal.port();
        if(durable.load(durable.context)||
           journal.open_existing({}, {}, {}, {}, {})||
           durable.replace(durable.context,{},{})||
           durable.load(durable.context))return 23;
        journal.close();
        if(journal.open_existing("thm_trust","peer",{}, {}, {})||
           durable.load(durable.context))return 23;
        PeerProvisionOwner unavailable({}, {}, durable);
        if(unavailable.current())return 23;
        NvsProvisionAuthority authority;
        if(authority.authority()||authority.open_existing("thm_trust","peer",{}, {}, {},0)||
           authority.authority())return 24;
        authority.close();
        if(authority.authority()||authority.checkpoint_generation(0))return 24;
    }
#endif
    {
        AnchoredCheckpoint anchored({},{});
        auto anchor_port=anchored.port();
        if(anchor_port.load(anchor_port.context)||anchor_port.replace(anchor_port.context,{},{}))return 15;
    }
    return 0;
}
}
int exchange_fixture() noexcept {
    using namespace thm::candidate;
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);
#ifdef ESP_PLATFORM
    if(auto result=sdk_tls_case();result!=0)return result;
    if(auto result=station_application_case();result!=0)return result;
    if(auto result=station_trust_case(false);result!=0)return result;
    if(auto result=station_trust_case(true);result!=0)return result;
    if(auto result=durable_service_case();result!=0)return result;
#endif
    if(auto result=raw_exchange_cases(wifi,store,modes);result!=0)return result;
    if(auto result=raw_challenge_cases(wifi,store,modes);result!=0)return result;
    if(auto result=provision_cases(wifi,modes);result!=0)return result;
    if(auto result=candidate_update_fixture();result!=0)return result;
    return candidate_signed_fixture();
}
#ifdef ESP_PLATFORM
// Object-file evidence only. Unreferenced section must be garbage-collected
// from the linked fixture. Extracted before any target execution.
[[gnu::used,gnu::section(".thm_layout_evidence")]]
static const std::uint32_t thm_layout_evidence[]{
    0x54484d31U,1U,
    sizeof(thm::qualification::ChallengeClient),
    sizeof(thm::qualification::layout_evidence::PreviousChallengeClientLayout),
    sizeof(thm::candidate::SignedApiIngress),
    sizeof(thm::qualification::layout_evidence::PreviousSignedIngressLayout),
    sizeof(thm::qualification::SignedReplyServer),
    sizeof(thm::qualification::layout_evidence::PreviousCompactServerLayout),
    sizeof(thm::qualification::layout_evidence::PreviousSignedServerLayout),
    sizeof(thm::qualification::PeerProvisionOwner),
    sizeof(thm::qualification::layout_evidence::PreviousProvisionOwnerLayout),
};
// Same compiler/ABI storage comparison for the Rev513 transport fields.
// This section is extracted from the object, never retained in the image.
[[gnu::used,gnu::section(".thm_printer_layout")]]
static const std::uint32_t thm_printer_layout[]{
    0x54484d50U,2U,
    thm::qualification::PrinterHttpExchange::transport_storage_bytes,
    thm::qualification::PrinterHttpExchange::previous_transport_storage_bytes,
    sizeof(thm::qualification::PrinterHttpExchange),
    sizeof(thm::qualification::CandidatePrinter),
    sizeof(thm::qualification::CandidateApplication),
    sizeof(thm::qualification::SdkLocalTls),
    thm::qualification::CandidatePrinter::http_storage_bytes
};
extern "C" void app_main(){if(exchange_fixture()!=0)std::abort();}
#endif
