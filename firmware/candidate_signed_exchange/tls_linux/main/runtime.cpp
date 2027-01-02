#include "../../selected_status_fixture.hpp"
#include "product_preferences.hpp"
#include "product_wifi.hpp"
#include "product_printer.hpp"
#include "product_diagnostics.hpp"
#include "product_maintenance.hpp"
#include "product_api.hpp"
#include "sdk_local_tls.hpp"
#include "candidate_application.hpp"
#include "network_owner_loop.hpp"
#include "sdk_network_owner_loop.hpp"
#include "sdk_async_preview_entry.hpp"
#include "selected_runtime.hpp"
#include "../../selected_local_presentation_checks.hpp"
#include "../../selected_safety_regression_checks.hpp"
#include "../../selected_application_checks.hpp"
#include "../../selected_connectivity_checks.hpp"
#include "linux_web_preview_checks.hpp"
#include "sdk_web_worker_checks.hpp"
#include "sdk_async_preview_checks.hpp"
#include "../../web_tcp_worker_checks.hpp"
#include "nvs_printer_trust.hpp"
#include "nvs_flash.h"
#include "mbedtls/x509.h"
#include "thm/http_response_reader.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include <array>
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sodium.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
namespace {
using namespace thm::qualification;
using namespace thm::candidate;
constexpr NetworkIdentity identity{1,1};
struct Witness {bool network{true},time{true};};
// Explicit software-only Wi-Fi transaction witness. No radio or
// physical authority. Root must still commit it. Durable trust tests
// separately seed the corresponding selected Wi-Fi record in test NVS.
struct RootNetwork {
    WifiProfileRecord record{1,10};
    std::optional<WifiSetupRequest> staged{};
    std::optional<WifiTrialEvidence> evidence{};
    NetworkIdentity id{1,1};
    bool available{true};
    // Fault injection only: simulate a conflicting authority completion at
    // the first borrowed network read after authenticated transport take.
    // A real provider must not consume the root's completion transition.
    NvsPrinterTrustAuthority* completion_conflict{};
    bool conflict_observed{};
    CandidateWifiSetup ports() noexcept {
        return {{this,
            [](void* p) noexcept -> std::optional<WifiProfileRecord>{return static_cast<RootNetwork*>(p)->record;},
            [](void* p,WifiSetupRequest const& r) noexcept {
                static_cast<RootNetwork*>(p)->staged=r;return true;
            },
            [](void* p) noexcept {return static_cast<RootNetwork*>(p)->evidence;},
            [](void* p,WifiSetupRequest const& r,WifiProfileRecord old,WifiProfileRecord next) noexcept {
                auto& f=*static_cast<RootNetwork*>(p);
                if(f.staged!=r||f.record!=old)return false;
                f.record=next;f.staged.reset();return true;
            },
            [](void* p,WifiSetupRequest const&) noexcept {
                static_cast<RootNetwork*>(p)->staged.reset();return true;
            }},
            {this,[](void* p,WifiSetupAction action,WifiSetupRequest const& r,NetworkTick now) noexcept {
                auto& f=*static_cast<RootNetwork*>(p);
                if(action==WifiSetupAction::commit){f.id={2,1};f.evidence=WifiTrialEvidence{r,f.id,now};}
                return true;
            }},
            {this,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
                auto& f=*static_cast<RootNetwork*>(p);
                if(!now||!f.available)return {};
                if(f.completion_conflict&&f.completion_conflict->complete_run()){
                    f.conflict_observed=true;f.completion_conflict=nullptr;
                }
                return NetworkStatus{LinkPhase::addressed,f.id,*now,*now};
            }},10000000};
    }
};
struct RootPreferences {
    thm::MockConfigRecord record{thm::mock_config_schema,1,{true,1}};
    unsigned writes{};
    CandidateLocalStorage ports() noexcept {
        return {{this,[](void* p) noexcept -> thm::ConfigRead{
            return {thm::ConfigReadStatus::record,static_cast<RootPreferences*>(p)->record};
        },[](void* p,thm::MockConfigRecord const& before,thm::MockConfigRecord const& after) noexcept {
            auto& f=*static_cast<RootPreferences*>(p);
            if(f.record!=before)return thm::ConfigCommit::not_committed;
            f.record=after;++f.writes;return thm::ConfigCommit::committed;
        }},{},0};
    }
};
[[noreturn]] void fail(char const* reason){
    std::fprintf(stderr,"THERMION_TLS_FAIL %s\n",reason);
    std::exit(1);
}
// The only synthetic security dependency of this storage fixture is
// the independent anchor. It is intentionally not represented as hardware
// rollback resistance. The NVS API and flash-emulated partition are real SDK.
struct TestPrinterAnchor {
    std::optional<CheckpointAnchor> value{};
    CheckpointAnchorPort port() noexcept {
        return {this,[](void* p) noexcept{return static_cast<TestPrinterAnchor*>(p)->value;},
            [](void* p,CheckpointAnchor const& before,CheckpointAnchor const& after) noexcept {
                auto& a=*static_cast<TestPrinterAnchor*>(p);
                if(a.value!=before||before.generation==UINT64_MAX||after.generation!=before.generation+1)return false;
                a.value=after;return true;
            }};
    }
};
constexpr PrinterTrustProfile empty_profile{17,0};
void seed_nvs(char const* space,char const* key,std::span<std::uint8_t const> bytes){
    // Test-only initialization of an otherwise empty flash-emulated partition.
    // Never linked into the ESP32-C3 qualification or application.
    nvs_handle_t h{};
    if(nvs_open_from_partition("thm_local",space,NVS_READONLY,&h)==ESP_OK){
        nvs_close(h);fail("unexpected preexisting fixture namespace");
    }
    if(nvs_open_from_partition("thm_local",space,NVS_READWRITE,&h)!=ESP_OK||!h)
        fail("test NVS namespace");
    const bool saved=nvs_set_blob(h,key,bytes.data(),bytes.size())==ESP_OK&&nvs_commit(h)==ESP_OK;
    nvs_close(h);
    if(!saved)fail("test NVS initial record");
}
void reopen_nvs(){
    if(nvs_flash_deinit_partition("thm_local")!=ESP_OK||
       nvs_flash_init_partition("thm_local")!=ESP_OK)fail("test NVS reopen");
}
void provision_nvs(TestPrinterAnchor& anchor,PrinterTrustProfile const& profile){
    if(nvs_flash_init_partition("thm_local")!=ESP_OK)fail("test NVS init");
    // Canonical selected Wi-Fi {generation 2, profile 20}; distinct
    // from the radio witness, and independently encoded for readback.
    constexpr std::array<std::uint8_t,20> wifi{'T','H','W','1',0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,20};
    seed_nvs("wifi_profile","selected",wifi);
    seed_nvs("printer_trust","profile",encode_printer_trust(empty_profile));
    anchor.value=printer_trust_anchor(empty_profile);
    if(!anchor.value||NvsPrinterTrustStore::load(17,anchor.port())!=empty_profile||
       NvsWifiProfileBackend::read_existing()!=profile.wifi||
       NvsPrinterTrustStore::replace(empty_profile,profile,anchor.port(),1000000,true)!=PrinterTrustCommit::committed)
        fail("SDK NVS provision");
    reopen_nvs();
    if(NvsPrinterTrustStore::load(17,anchor.port())!=profile||
       NvsWifiProfileBackend::read_existing()!=profile.wifi)fail("SDK NVS persisted profile");
    std::printf("THERMION_TLS_NVS_PROFILE_REOPEN PASS\n");
}
void disable_nvs(TestPrinterAnchor& anchor,PrinterTrustProfile const& profile){
    auto disabled=empty_profile;disabled.generation=profile.generation+1;
    if(NvsPrinterTrustStore::replace(profile,disabled,anchor.port(),1000000,true)!=PrinterTrustCommit::committed)
        fail("SDK NVS durable revoke");
    reopen_nvs();
    NvsPrinterTrustAuthority fresh(17,anchor.port());
    if(NvsPrinterTrustStore::load(17,anchor.port())!=disabled||
       fresh.issue({TransportLane::http,identity,1,1},1000000,true))fail("SDK NVS disabled reopen");
    std::printf("THERMION_TLS_NVS_DISABLED_REOPEN PASS\n");
}
[[gnu::noinline]] void completion_conflict_cases(CheckpointAnchorPort anchor,LanTlsEndpoint endpoint,
    std::span<unsigned char const> ca,TlsWallTimePort wall,SessionToken root_token,
    pa::AdvisoryConfig const& cfg){
    using R=PeriodicPrinterProgress;
    // Two additional authenticated synthetic responses exercise
    // both normal termination branches: exhausted count and a next
    // interval that cannot fit before the absolute run deadline.
    for(unsigned count:{1U,2U}){
        RootNetwork conflict_network;
        auto conflict_ports=conflict_network.ports();
        NvsPrinterTrustAuthority conflict_authority(17,anchor);
        conflict_ports.printer_tls_trust=conflict_authority.port();
        // Explicit test-only storage; do not add a second large root to the
        // SDK main task's stack. Reset before borrowed authority/network expire.
        static std::optional<CandidateApplication> storage;
        auto& conflicted=storage.emplace(thm::MockSafetyConfig{{11,22,{1,2,3},10,2},7,100,200},
                                         thm::NumericMockConfig{2,1,100,5},10000000,1,
                                         CandidateLocalStorage{},ImageTrustPolicy{},conflict_ports);
        if(conflicted.begin_wifi_setup(1,1,20,5000000,true)!=WifiSetupResult::testing||
           conflicted.confirm_wifi_setup(1,true)!=WifiSetupResult::committed||
           !conflicted.select_printer(conflict_ports.network,cfg)||
           !conflicted.start_periodic_printer(conflict_authority,endpoint,"thermion.test",ca,
                                              wall,root_token,60000000,5000000,count,true)||
           conflicted.poll_periodic_printer()!=R::pending)
            fail("periodic completion conflict fixture");
        conflict_network.completion_conflict=&conflict_authority;
        auto result=R::pending;
        for(unsigned i=0;i<2000&&result==R::pending;++i){
            result=conflicted.poll_periodic_printer();
            if(result==R::pending){timespec pause{0,1000000};(void)nanosleep(&pause,nullptr);}
        }
        auto next=root_token;++next.session;
        if(!conflict_network.conflict_observed||result!=R::refused||
           conflicted.next_printer_poll_tick()||conflicted.poll_periodic_printer()!=R::refused||
           conflicted.printer_view().network||
           conflicted.wifi_connection_state()!=WifiConnectionState::admitted||
           conflicted.start_periodic_printer(conflict_authority,endpoint,"thermion.test",ca,
                                             wall,next,750000,5000000,1,true)||
           conflict_authority.restart(next,2000000,true))
            fail("periodic completion conflict not refused and retired");
        storage.reset();
    }
    std::printf("THERMION_TLS_PERIODIC_COMPLETION_REFUSAL 2/2 PASS\n");

}
// Keep the selected-only qualification temporaries out of app_main's
// shared SDK task frame. Other TLS modes must not inherit these locals.
[[gnu::noinline]] void selected_mixed_input_checks(TaskHandle_t task) noexcept {
    auto post=[&](std::uint32_t value) noexcept {
        return xTaskNotify(task,value,eSetBits)==pdPASS;
    };
    static SelectedRuntimeRoot mixed_root;
    SdkNetworkOwnerLoop mixed_loop(mixed_root,task,1000,5000);
    SelectedLocalInputStream input(31);
    using S=SelectedInputStatus;
    using D=SelectedStatusDelivery;
    constexpr std::string_view wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    const auto present=[](char const*) noexcept {return true;};
    if(!input.stop(post)||!mixed_loop.try_advance().stop||
       !mixed_root.initialize_thermal_denial()||
       mixed_loop.try_advance().network.state!=NetworkLoopState::serviced||
       input.presentation(31,1,post)!=S::posted||!mixed_loop.try_advance().display)
        fail("selected mixed stream setup");
    SelectedStatusObservation observed;
    auto read=[&](std::uint64_t session,std::uint64_t seq) noexcept {
        return selected_runtime_local_status(mixed_root,mixed_loop,input,session,seq,
            true,wire,observed.sink(),post,present);
    };
    if(read(32,2)!=D::refused||read(31,1)!=D::refused||observed.calls||
       read(31,2)!=D::delivered||observed.calls!=1||observed.status()!=200||
       read(31,2)!=D::refused||observed.calls!=1||
       input.presentation(31,2,post)!=S::replay||
       input.presentation(31,3,post)!=S::posted||!mixed_loop.try_advance().display)
        fail("selected mixed stream sequence");
    if(!input.stop(post)||read(31,4)!=D::refused||observed.calls!=1||
       mixed_root.thermal_denial_observed()||
       mixed_loop.try_advance().network.state!=NetworkLoopState::serviced||
       read(31,6)!=D::refused||observed.calls!=1||mixed_root.owner_available()||
       read(31,5)!=D::refused)
        fail("selected mixed stream STOP/gap/loss precedence");
    static SelectedRuntimeRoot failed_root;
    SdkNetworkOwnerLoop failed_loop(failed_root,task,1000,5000);
    SelectedLocalInputStream failed_input(31);
    if(failed_root.local_stop()!=thm::LocalStopStatus::delivered_mock||
       failed_loop.try_advance().network.state!=NetworkLoopState::serviced||
       !failed_loop.request_local_read(failed_root,1))
        fail("selected mixed failed post setup");
    // An already burned read identity cannot be staged again;
    // the loss adapter also fails. No grant or delivery survives.
    if(selected_runtime_local_status(failed_root,failed_loop,failed_input,31,1,true,wire,
       observed.sink(),[](std::uint32_t) noexcept {return false;},present)!=D::refused||
       failed_root.owner_available()||observed.calls!=1)
        fail("selected mixed failed post retirement");
    (void)failed_loop.try_advance(); // drain the isolated test slot
    std::puts("THERMION_SDK_SELECTED_MIXED_INPUT PASS");
}
// Isolate selected-only startup failure checks from unrelated TLS modes.
[[gnu::noinline]] void selected_startup_failure_checks(TaskHandle_t task) noexcept {
    auto post=[&](std::uint32_t value) noexcept {
        return xTaskNotify(task,value,eSetBits)==pdPASS;
    };
    using B=SelectedBootStatus;
    static SelectedRuntimeRoot sink_failed,stopped;
    SdkNetworkOwnerLoop sink_failed_loop(sink_failed,task,1000,5000),stopped_loop(stopped,task,1000,5000);
    SelectedLocalInputStream sink_input(1),stopped_input(1);
    unsigned calls=0;
    const SelectedStatusSink fail_sink{&calls,[](void* opaque,SelectedStatusResponse const&) noexcept {
        ++*static_cast<unsigned*>(opaque);return false;
    }};
    const auto present=[](char const*) noexcept {return true;};
    if(selected_runtime_startup(sink_failed,sink_failed_loop,sink_input,post,present,fail_sink)!=B::status_delivery_failed||
       calls!=1||sink_failed.owner_available()||!sink_failed.inhibited())
        fail("selected real startup failed sink");
    // Posting STOP from the presentation callback simulates a
    // queued trusted local STOP before the final read dispatch.
    auto stop_present=[&](char const*) noexcept {return signal_owner_stop(task);};
    if(selected_runtime_startup(stopped,stopped_loop,stopped_input,post,stop_present,fail_sink)!=B::status_delivery_failed||
       calls!=1||stopped.owner_available()||!stopped.inhibited())
        fail("selected real startup STOP supersession");
    std::puts("THERMION_SDK_SELECTED_STARTUP_STATUS_FAILURES PASS");
}


// Exercise the actual startup-to-steady handoff with the same SDK task,
// root, input stream and production sinks. Keep qualification locals out
// of the shared app_main frame.
[[gnu::noinline]] SelectedBootStatus selected_startup_handoff(SelectedRuntimeRoot& root,
    SdkNetworkOwnerLoop<SelectedRuntimeRoot>& owner,TaskHandle_t task) noexcept {
    SelectedRuntimeOwnerSession session(root,owner);
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[&](char const* report) noexcept {return selected_runtime_publish(root,report);};
    const auto boot=session.startup(post,present,SelectedStatusSink{nullptr,selected_runtime_publish_status});
    if(boot==SelectedBootStatus::ready&&!selected_runtime_handoff(session,post,present,
       SelectedStatusSink{nullptr,selected_runtime_publish_steady_status},
       SelectedPreviewSink{nullptr,selected_runtime_publish_steady_preview}))fail("selected steady handoff");
    if(boot==SelectedBootStatus::ready&&!selected_runtime_publish_application(root))
        fail("selected application manifest");
    return boot;
}
template<std::uint32_t Priority>
[[gnu::noinline]] void selected_steady_priority_check(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;
    static SelectedRuntimeRoot root;
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    SelectedRuntimeOwnerSession session(root,owner);
    SelectedStatusObservation observed;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    constexpr auto terminal=Priority==owner_input_loss_bit?D::input_lost:D::notification_invalid;
    if(session.startup(post,present,observed.sink())!=SelectedBootStatus::ready||
       session.request_status(1,3,thm::WebMethod::get,post)!=S::posted||!post(Priority)||
       session.advance(present,observed.sink())!=terminal||observed.calls!=1||
       root.owner_available()||!root.inhibited()||
       session.request_status(1,4,thm::WebMethod::get,post)!=S::invalid||
       session.advance(present,observed.sink())!=D::refused)
        fail("selected steady priority retirement");
}
[[gnu::noinline]] void selected_steady_failure_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    {
        static SelectedRuntimeRoot missing;
        SdkNetworkOwnerLoop missing_owner(missing,task,1000,5000);
        SelectedRuntimeOwnerSession missing_session(missing,missing_owner);
        SelectedStatusObservation missing_observed;
        if(missing_session.startup(post,present,missing_observed.sink())!=B::ready||
           missing_session.request_status(1,3,thm::WebMethod::get,post)!=S::posted||
           missing_owner.try_advance().network.state!=NetworkLoopState::waiting||
           missing_session.advance(present,missing_observed.sink())!=D::refused||
           missing_observed.calls!=1||missing.owner_available()||!missing.inhibited())
            fail("selected steady missing notification");
    }
    {
        static SelectedRuntimeRoot failed;
        SdkNetworkOwnerLoop failed_owner(failed,task,1000,5000);
        SelectedRuntimeOwnerSession failed_session(failed,failed_owner);
        SelectedStatusObservation failed_observed;
        if(failed_session.startup(post,present,failed_observed.sink())!=B::ready||
           failed_session.request_status(1,4,thm::WebMethod::get,[](std::uint32_t) noexcept {return false;})!=S::loss_post_failed||
           failed_session.advance(present,failed_observed.sink())!=D::refused||
           failed_observed.calls!=1||failed.owner_available()||!failed.inhibited())
            fail("selected steady failed loss post");
    }
    {
        static SelectedRuntimeRoot sink_failed;
        SdkNetworkOwnerLoop sink_owner(sink_failed,task,1000,5000);
        SelectedRuntimeOwnerSession sink_session(sink_failed,sink_owner);
        SelectedStatusObservation sink_observed;
        if(sink_session.startup(post,present,sink_observed.sink())!=B::ready||
           !sink_owner.request_local_read(sink_failed,3)||
           sink_session.advance(present,sink_observed.sink())!=D::keep_running||sink_observed.calls!=1||
           capture_status_probe(sink_failed,sink_owner,true,"GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n",3).status()!=403||
           sink_session.request_status(1,3,thm::WebMethod::get,post)!=S::loss_posted||
           sink_session.advance(present,sink_observed.sink())!=D::input_lost||
           sink_failed.owner_available())
            fail("selected steady unbound grant refusal");
    }
    {
        static SelectedRuntimeRoot failed_delivery;
        SdkNetworkOwnerLoop delivery_owner(failed_delivery,task,1000,5000);
        SelectedRuntimeOwnerSession delivery_session(failed_delivery,delivery_owner);
        SelectedStatusObservation sink_observed;
        unsigned failed_calls=0;
        const SelectedStatusSink fail_sink{&failed_calls,[](void* context,SelectedStatusResponse const&) noexcept {
            ++*static_cast<unsigned*>(context);return false;
        }};
        if(delivery_session.startup(post,present,sink_observed.sink())!=B::ready||
           delivery_session.request_status(1,3,thm::WebMethod::get,post)!=S::posted||
           delivery_session.advance(present,fail_sink)!=D::refused||failed_calls!=1||
           failed_delivery.owner_available()||!failed_delivery.inhibited()||
           delivery_session.advance(present,fail_sink)!=D::refused||failed_calls!=1)
            fail("selected steady failed sink retirement");
    }
}
// Real notification slot, no extra producer or route. Separate root per
// terminal scenario; every test observes delivery counts, not physical STOP.
[[gnu::noinline]] void selected_mixed_steady_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observation;
        unsigned presentations=0;char const* report=nullptr;
        const auto present=[&](char const* value) noexcept {++presentations;report=value;return true;};
        if(session.request_presentation(1,1,post)!=S::invalid||session.request_stop(post)!=S::invalid||
           session.request_loss(post)!=S::invalid||
           session.startup(post,present,observation.sink())!=B::ready||presentations!=1||
           session.request_presentation(7,3,post)!=S::invalid||session.request_presentation(1,2,post)!=S::replay||
           session.request_presentation(1,3,post)!=S::posted||session.request_status(1,4,thm::WebMethod::get,post)!=S::invalid||
           session.advance(present,observation.sink())!=D::keep_running||presentations!=2||
           report!=selected_runtime_boot_report||observation.calls!=1||
           session.request_status(1,4,thm::WebMethod::get,post)!=S::posted||session.request_presentation(1,5,post)!=S::invalid||
           session.request_stop(post)!=S::posted||session.request_stop(post)!=S::invalid||
           session.advance(present,observation.sink())!=D::keep_running||observation.calls!=1||
           presentations!=2||root.thermal_denial_observed()||
           session.advance(present,observation.sink())!=D::keep_running||
           session.request_presentation(1,5,post)!=S::posted||
           session.advance(present,observation.sink())!=D::keep_running||presentations!=3||
           report!=selected_runtime_stale_report||
           session.request_status(1,6,thm::WebMethod::get,post)!=S::posted||
           session.advance(present,observation.sink())!=D::keep_running||observation.calls!=2||
           observation.projection()!=SelectedStatus::stale||
           session.request_presentation(1,7,post)!=S::posted||session.request_loss(post)!=S::loss_posted||
           session.request_loss(post)!=S::loss_posted||
           session.advance(present,observation.sink())!=D::input_lost||presentations!=3||observation.calls!=2||
           root.owner_available()||!root.inhibited()||session.request_stop(post)!=S::invalid)
            fail("mixed steady ingress sequence, STOP, loss and stale projection");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observation;unsigned presentations=0;
        const auto present=[&](char const*) noexcept {++presentations;return true;};
        if(session.startup(post,present,observation.sink())!=B::ready||
           session.request_presentation(1,3,post)!=S::posted||
           owner.try_advance().display==std::nullopt||
           session.advance(present,observation.sink())!=D::refused||presentations!=1||
           observation.calls!=1||root.owner_available()||!root.inhibited())
            fail("mixed steady missing presentation");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observation;unsigned presentations=0;
        const auto present=[&](char const*) noexcept {++presentations;return true;};
        if(session.startup(post,present,observation.sink())!=B::ready||!post(owner_display_bit)||
           session.advance(present,observation.sink())!=D::refused||presentations!=1||root.owner_available())
            fail("mixed steady unbound presentation");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observation;
        const auto present=[](char const*) noexcept {return true;};
        const auto fail_stop=[&](std::uint32_t bits) noexcept {return bits!=owner_stop_bit&&post(bits);};
        if(session.startup(post,present,observation.sink())!=B::ready||
           session.request_stop(fail_stop)!=S::loss_posted||
           session.advance(present,observation.sink())!=D::input_lost||root.owner_available()||
           observation.calls!=1||!root.inhibited())fail("mixed steady STOP post escalation");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observation;
        const auto present=[](char const*) noexcept {return true;};
        const auto fail_post=[](std::uint32_t) noexcept {return false;};
        if(session.startup(post,present,observation.sink())!=B::ready||
           session.request_loss(fail_post)!=S::loss_post_failed||
           session.advance(present,observation.sink())!=D::refused||root.owner_available()||!root.inhibited())
            fail("mixed steady loss delivery failure");
    }
    std::puts("THERMION_SDK_SELECTED_MIXED_STEADY PASS");
}

// A synchronous callback can borrow a projection but cannot recursively
// enter the same selected session. Actual queued STOP remains pending for
// the subsequent owner turn; refusal does not become a terminal claim.
[[gnu::noinline]] void selected_session_reentry_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    static SelectedRuntimeRoot root;
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    SelectedRuntimeOwnerSession session(root,owner);
    SelectedStatusObservation observation;
    unsigned posts=0,attempts=0,denied=0,presented=0;
    const auto post=[&](std::uint32_t bits) noexcept {++posts;return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    const auto nested=[&]() noexcept {
        ++attempts;
        if(session.request_presentation(1,4,post)==S::invalid&&
           session.request_status(1,4,thm::WebMethod::get,post)==S::invalid&&
           session.request_stop(post)==S::invalid&&session.request_loss(post)==S::invalid&&
           session.advance(present,observation.sink())==D::refused&&
           session.startup(post,present,observation.sink())!=B::ready)++denied;
    };
    if(session.startup(post,present,observation.sink())!=B::ready)fail("selected session reentry startup");
    const auto before=posts;
    const auto nested_post=[&](std::uint32_t bits) noexcept {nested();return post(bits);};
    if(session.request_presentation(1,3,nested_post)!=S::posted||posts!=before+1||attempts!=1||denied!=1)
        fail("selected session reentry post isolation");
    const auto nested_present=[&](char const* report) noexcept {
        ++presented;nested();
        return report==selected_runtime_boot_report&&post(owner_stop_bit);
    };
    if(session.advance(nested_present,observation.sink())!=D::keep_running||
       presented!=1||attempts!=2||denied!=2||posts!=before+2||observation.calls!=1||
       session.request_status(1,4,thm::WebMethod::get,post)!=S::posted||
       session.advance(present,observation.sink())!=D::keep_running||
       observation.calls!=1||root.thermal_denial_observed()||
       session.advance(present,observation.sink())!=D::keep_running||
       session.request_status(1,5,thm::WebMethod::get,post)!=S::posted)fail("selected session reentry presentation preserves queued STOP");
    struct SinkContext {decltype(nested)* callback;unsigned calls{};};
    SinkContext context{&nested};
    const SelectedStatusSink sink{&context,[](void* opaque,SelectedStatusResponse const& response) noexcept {
        auto& c=*static_cast<SinkContext*>(opaque);++c.calls;(*c.callback)();
        return response.status()==200&&response.projection()==SelectedStatus::stale;
    }};
    if(session.advance(present,sink)!=D::keep_running||context.calls!=1||
       attempts!=3||denied!=3||!root.owner_available()||!root.inhibited()||
       session.request_loss(nested_post)!=S::loss_posted||attempts!=4||denied!=4||
       session.advance(present,observation.sink())!=D::input_lost||root.owner_available()||
       !root.inhibited()||observation.calls!=1)fail("selected session reentry status and loss");
    std::puts("THERMION_SDK_SELECTED_SESSION_REENTRY PASS");
}

// Terminal session ownership cannot be bypassed through the lower SDK
// adapter. A refused call must not take the trusted task notification;
// qualification observes and clears the actual bit only after refusal.
[[gnu::noinline]] void selected_session_revocation_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    const auto empty=[](NetworkOwnerEventResult const& r) noexcept {
        return r.network.state==NetworkLoopState::invalid&&!r.network.turn&&!r.network.wake&&!r.stop&&!r.display;
    };
    const auto revoked=[&](SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& owner) noexcept {
        bool consumed=false;
        return !owner.owns_current(root)&&!owner.dispatch_available(root)&&!owner.request_local_read(root,99)&&
            !owner.consume_local_read(root,99,[&]() noexcept {consumed=true;})&&!consumed&&
            empty(owner.try_advance())&&empty(owner.advance())&&empty(owner.advance_until(1))&&
            !root.owner_available()&&root.inhibited();
    };
    const auto take_exact=[](std::uint32_t expected) noexcept {
        std::uint32_t bits=0;
        return xTaskNotifyWait(0,UINT32_MAX,&bits,0)==pdTRUE&&bits==expected;
    };
    {
        static SelectedRuntimeRoot root,foreign;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession wrong(foreign,owner),session(root,owner);
        SelectedStatusObservation observed;
        const auto fail_post=[](std::uint32_t) noexcept {return false;};
        if(wrong.startup(post,present,observed.sink())==B::ready||!owner.dispatch_available(root)||
           session.startup(post,present,observed.sink())!=B::ready||
           session.request_status(1,3,thm::WebMethod::get,post)!=S::posted||
           session.request_loss(fail_post)!=S::loss_post_failed||
           session.advance(present,observed.sink())!=D::refused||!revoked(root,owner)||
           !take_exact(owner_status_read_bit)||observed.calls!=1)
            fail("selected session failed-loss revocation");
        SelectedRuntimeOwnerSession replacement(root,owner);
        if(replacement.startup(post,present,observed.sink())==B::ready||observed.calls!=1)
            fail("selected retired session must not rebind");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observed;
        struct SinkContext {TaskHandle_t task;unsigned calls{};};
        SinkContext ctx{task};
        const SelectedStatusSink sink{&ctx,[](void* opaque,SelectedStatusResponse const&) noexcept {
            auto& c=*static_cast<SinkContext*>(opaque);++c.calls;
            (void)signal_owner_stop(c.task);return false;
        }};
        if(session.startup(post,present,observed.sink())!=B::ready||
           session.request_status(1,3,thm::WebMethod::get,post)!=S::posted||
           session.advance(present,sink)!=D::refused||ctx.calls!=1||!revoked(root,owner)||
           !take_exact(owner_stop_bit)||observed.calls!=1)
            fail("selected session failed sink revocation preserves real STOP bit");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation observed;
        if(session.startup(post,present,observed.sink())!=B::ready||
           session.request_loss(post)!=S::loss_posted||
           session.advance(present,observed.sink())!=D::input_lost||
           !revoked(root,owner)||observed.calls!=1)
            fail("selected session delivered-loss revocation");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        const SelectedStatusSink sink{nullptr,[](void*,SelectedStatusResponse const&) noexcept {return false;}};
        if(session.startup(post,present,sink)!=B::status_delivery_failed||!revoked(root,owner))
            fail("selected session failed startup revocation");
    }
    std::puts("THERMION_SDK_SELECTED_SESSION_REVOCATION PASS");
}

// Typed read intent is admitted in the persistent session, not a new
// parser, listener or provider. Inspect HEAD metadata and GET bytes only
// inside the synchronous owner sink; no borrowed request is retained.
[[gnu::noinline]] void selected_session_typed_read_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    using M=thm::WebMethod;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    const auto no_notification=[]() noexcept {
        std::uint32_t bits=0;return xTaskNotifyWait(0,UINT32_MAX,&bits,0)!=pdTRUE;
    };
    {
        static SelectedRuntimeRoot root,foreign;
        SdkNetworkOwnerLoop owner(root,task,1000,5000),wrong_task(root,nullptr,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner),wrong_root(foreign,owner),wrong_binding(root,wrong_task);
        SelectedStatusObservation startup;
        struct ReadContext {
            M method;SelectedStatus expected;unsigned calls{};std::size_t length{};
            [[nodiscard]] SelectedStatusSink sink() noexcept {
                return {this,[](void* opaque,SelectedStatusResponse const& r) noexcept {
                    auto& c=*static_cast<ReadContext*>(opaque);++c.calls;c.length=r.content_length();
                    return r.status()==200&&r.projection()==c.expected&&r.content_type()=="application/json"&&
                        r.cache_control()=="no-store"&&r.allow().empty()&&c.length>0&&c.length<=512&&
                        (c.method==M::head?r.body().empty():r.body().size()==c.length);
                }};
            }
        } head{M::head,SelectedStatus::mock_denial_observed},get{M::get,SelectedStatus::mock_denial_observed},
          stale{M::get,SelectedStatus::stale};
        if(session.startup(post,present,startup.sink())!=B::ready||startup.calls!=1||
           wrong_root.request_status(1,3,M::head,post)!=S::invalid||
           wrong_binding.request_status(1,3,M::head,post)!=S::invalid||
           session.request_status(1,9,M::unsupported,post)!=S::invalid||
           session.request_status(1,3,M::invalid,post)!=S::invalid||
           session.request_status(1,3,static_cast<M>(255),post)!=S::invalid||
           session.request_status(2,3,M::head,post)!=S::invalid||!no_notification()||
           session.request_status(1,3,M::head,post)!=S::posted||
           session.request_status(1,4,M::get,post)!=S::invalid||
           session.request_status(1,4,M::unsupported,post)!=S::invalid||
           session.request_status(2,3,M::get,post)!=S::invalid||
           session.advance(present,head.sink())!=D::keep_running||head.calls!=1||
           session.request_status(1,3,M::get,post)!=S::replay||!no_notification()||
           session.request_status(1,4,M::get,post)!=S::posted||
           session.advance(present,get.sink())!=D::keep_running||get.calls!=1||head.length!=get.length)
            fail("selected typed HEAD/GET identity, metadata and refusals");
        if(session.request_status(1,5,M::head,post)!=S::posted||!post(owner_stop_bit)||
           session.advance(present,head.sink())!=D::keep_running||head.calls!=1||
           root.thermal_denial_observed()||
           session.advance(present,head.sink())!=D::keep_running||
           session.request_status(1,5,M::get,post)!=S::replay||
           session.request_status(1,6,M::get,post)!=S::posted||
           session.advance(present,stale.sink())!=D::keep_running||stale.calls!=1||
           session.request_status(1,7,M::head,post)!=S::posted||
           session.request_loss(post)!=S::loss_posted||
           session.advance(present,head.sink())!=D::input_lost||head.calls!=1||
           owner.dispatch_available(root)||root.owner_available()||!root.inhibited()||
           session.request_status(1,8,M::head,post)!=S::invalid)
            fail("selected typed read STOP/loss priority, no stale method or revival");
    }
    {
        // An already granted lower read is not consumed by invalid methods,
        // a foreign stream or a replay. Observe only the actual grant.
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation startup;
        bool consumed=false;
        if(session.startup(post,present,startup.sink())!=B::ready||
           !owner.request_local_read(root,3)||owner.try_advance().network.state!=NetworkLoopState::waiting||
           session.request_status(1,9,M::unsupported,post)!=S::invalid||
           session.request_status(2,3,M::head,post)!=S::invalid||
           session.request_status(1,2,M::get,post)!=S::replay||
           !no_notification()||
           !owner.consume_local_read(root,3,[&]() noexcept {consumed=true;})||!consumed||
           owner.consume_local_read(root,3,[]() noexcept {})||
           session.request_loss(post)!=S::loss_posted||
           session.advance(present,startup.sink())!=D::input_lost||startup.calls!=1)
            fail("selected typed refused ingress must not discard lower grant");
    }
    std::puts("THERMION_SDK_SELECTED_SESSION_TYPED_READ PASS");
}

// Actual SDK notification/grant, not a transfer or response-byte path.
[[gnu::noinline]] void selected_session_preview_metadata_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    using M=thm::WebMethod;using E=SelectedPreviewEncoding;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    struct Metadata {
        M method;unsigned code;SelectedStatus state;unsigned calls{};std::size_t length{};
        [[nodiscard]] SelectedPreviewSink sink() noexcept {
            return {this,[](void* opaque,SelectedPreviewMetadata const& r) noexcept {
                auto& c=*static_cast<Metadata*>(opaque);++c.calls;c.length=r.content_length();
                return r.status()==c.code&&r.method()==c.method&&r.projection()==c.state&&
                    r.cache_control()=="no-store"&&
                    (c.code==200?(c.length>0&&r.content_encoding()=="gzip"&&!r.content_type().empty()&&r.vary()=="Accept-Encoding"):
                     (c.length==0&&r.content_encoding().empty()&&r.content_type().empty()&&
                      r.vary()==(c.code==406?"Accept-Encoding":"")));
            }};
        }
    };
    {
        static SelectedRuntimeRoot root,foreign;
        SdkNetworkOwnerLoop owner(root,task,1000,5000),wrong_task(root,nullptr,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner),wrong_root(foreign,owner),wrong_binding(root,wrong_task);
        SelectedStatusObservation status;
        Metadata head{M::head,200,SelectedStatus::mock_denial_observed},get{M::get,200,SelectedStatus::mock_denial_observed},
            unacceptable{M::get,406,SelectedStatus::mock_denial_observed},stale{M::head,403,SelectedStatus::stale};
        if(session.startup(post,present,status.sink())!=B::ready||
           wrong_root.request_preview(1,3,M::head,E::gzip,post)!=S::invalid||
           wrong_binding.request_preview(1,3,M::head,E::gzip,post)!=S::invalid||
           session.request_preview(2,3,M::head,E::gzip,post)!=S::invalid||
           session.request_preview(1,9,M::unsupported,E::gzip,post)!=S::invalid||
           session.request_preview(1,3,M::head,static_cast<E>(255),post)!=S::invalid||
           session.request_preview(1,3,M::head,E::absent,post)!=S::posted||
           session.request_status(1,4,M::get,post)!=S::invalid||
           session.request_preview(1,4,M::get,E::identity,post)!=S::invalid||
           session.advance(present,status.sink(),head.sink())!=D::keep_running||head.calls!=1||status.calls!=1||
           session.request_status(1,3,M::head,post)!=S::replay||
           session.request_preview(1,4,M::get,E::gzip,post)!=S::posted||
           session.advance(present,status.sink(),get.sink())!=D::keep_running||get.calls!=1||get.length!=head.length||
           session.request_preview(1,5,M::get,E::identity,post)!=S::posted||
           session.advance(present,status.sink(),unacceptable.sink())!=D::keep_running||unacceptable.calls!=1||
           session.request_preview(1,6,M::head,E::gzip,post)!=S::posted||!post(owner_stop_bit)||
           session.advance(present,status.sink(),head.sink())!=D::keep_running||head.calls!=1||
           session.advance(present,status.sink(),head.sink())!=D::keep_running||
           session.request_preview(1,7,M::head,E::gzip,post)!=S::posted||
           session.advance(present,status.sink(),stale.sink())!=D::keep_running||stale.calls!=1||
           session.request_status(1,8,M::get,post)!=S::posted||
           session.advance(present,status.sink(),head.sink())!=D::keep_running||status.calls!=2||
           status.projection()!=SelectedStatus::stale||
           session.request_preview(1,9,M::head,E::gzip,post)!=S::posted||
           session.request_loss(post)!=S::loss_posted||
           session.advance(present,status.sink(),stale.sink())!=D::input_lost||stale.calls!=1||
           owner.dispatch_available(root)||session.request_preview(1,10,M::head,E::gzip,post)!=S::invalid)
            fail("selected preview metadata admission, parity, priority and stale denial");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation status;
        bool consumed=false;
        if(session.startup(post,present,status.sink())!=B::ready||
           !owner.request_local_read(root,3)||owner.try_advance().network.state!=NetworkLoopState::waiting||
           session.request_preview(2,3,M::head,E::gzip,post)!=S::invalid||
           session.request_preview(1,3,M::invalid,E::gzip,post)!=S::invalid||
           session.request_preview(1,2,M::get,E::gzip,post)!=S::replay||
           !owner.consume_local_read(root,3,[&]() noexcept {consumed=true;})||!consumed||
           session.request_loss(post)!=S::loss_posted||
           session.advance(present,status.sink())!=D::input_lost)
            fail("selected rejected preview does not discard lower grant");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation status;
        if(session.startup(post,present,status.sink())!=B::ready||
           session.request_preview(1,3,M::head,E::gzip,post)!=S::posted||
           session.advance(present,status.sink())!=D::refused||
           root.owner_available()||owner.dispatch_available(root)||!root.inhibited())
            fail("selected preview missing sink retires bound owner");
    }
    std::puts("THERMION_SDK_SELECTED_SESSION_PREVIEW_METADATA PASS");
}

// Missing/cancelled publication is never a successful handoff, even
// when the priority owner turn returned keep_running. Actual SDK bits.
[[gnu::noinline]] void selected_handoff_delivery_checks(TaskHandle_t task) noexcept {
    using B=SelectedBootStatus;using M=thm::WebMethod;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    struct Preview {unsigned calls{};bool succeed{};
        [[nodiscard]] SelectedPreviewSink sink() noexcept {
            return {this,[](void* opaque,SelectedPreviewMetadata const& meta) noexcept {
                auto& c=*static_cast<Preview*>(opaque);++c.calls;
                return c.succeed&&meta.status()==200&&meta.method()==M::head&&meta.content_length()>0;
            }};
        }
    };
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation status;Preview preview{0,true};
        const auto cancel=[&](std::uint32_t bits) noexcept {return post(bits|owner_stop_bit);};
        if(session.startup(post,present,status.sink())!=B::ready||
           selected_runtime_handoff(session,cancel,present,status.sink(),preview.sink())||
           status.calls!=1||preview.calls||owner.dispatch_available(root)||root.owner_available()||!root.inhibited())
            fail("selected handoff cancelled presentation");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation status;Preview preview{0,true};
        const auto cancel=[&](char const*) noexcept {return post(owner_stop_bit);};
        if(session.startup(post,present,status.sink())!=B::ready||
           selected_runtime_handoff(session,post,cancel,status.sink(),preview.sink())||
           status.calls!=1||preview.calls||owner.dispatch_available(root)||root.owner_available())
            fail("selected handoff cancelled status");
    }
    {
        static SelectedRuntimeRoot root;
        SdkNetworkOwnerLoop owner(root,task,1000,5000);
        SelectedRuntimeOwnerSession session(root,owner);
        SelectedStatusObservation status;Preview preview{0,false};
        if(session.startup(post,present,status.sink())!=B::ready||
           selected_runtime_handoff(session,post,present,status.sink(),preview.sink())||
           status.calls!=2||preview.calls!=1||owner.dispatch_available(root)||root.owner_available())
            fail("selected handoff failed preview sink");
    }
    std::puts("THERMION_SDK_SELECTED_HANDOFF_DELIVERY PASS");
}

// Raw SDK entry must not bypass the persistent session while an external
// post/presentation callback is active. A real queued bit is left pending;
// after callback exit the rightful owner consumes the original bit.
[[gnu::noinline]] void selected_callback_isolation_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    using M=thm::WebMethod;using E=SelectedPreviewEncoding;
    static SelectedRuntimeRoot root;
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    SelectedRuntimeOwnerSession session(root,owner);
    SelectedStatusObservation status;
    unsigned checked=0,presented=0,posted=0;
    const auto empty=[](NetworkOwnerEventResult const& event) noexcept {
        return event.network.state==NetworkLoopState::invalid&&!event.network.turn&&!event.network.wake&&!event.stop&&!event.display;
    };
    const auto denied=[&]() noexcept {
        ++checked;bool consumed=false,readiness=false;
        if(owner.owns_current(root)||owner.dispatch_available(root)||owner.request_local_read(root,99)||
           owner.consume_local_read(root,99,[&]() noexcept {consumed=true;})||consumed||
           !empty(owner.try_advance())||!empty(owner.advance())||
           !empty(owner.advance_until(1,[&]() noexcept {readiness=true;return true;}))||readiness||
           session.abort_handoff())return false;
        owner.reject_local_read(root,99);owner.discard_local_read(root);
        return true;
    };
    const auto post=[&](std::uint32_t bits) noexcept {
        ++posted;return xTaskNotify(task,bits,eSetBits)==pdPASS&&denied();
    };
    const auto startup_present=[&](char const*) noexcept {++presented;return denied();};
    if(session.startup(post,startup_present,status.sink())!=B::ready||
       status.calls!=1||presented!=1||posted!=2||checked!=3||!owner.dispatch_available(root))
        fail("selected raw callback isolation during startup");
    const auto present=[&](char const*) noexcept {
        ++presented;return xTaskNotify(task,owner_stop_bit,eSetBits)==pdPASS&&denied();
    };
    const auto quiet=[](char const*) noexcept {return true;};
    if(session.request_presentation(1,3,post)!=S::posted||
       session.advance(present,status.sink())!=D::keep_running||
       presented!=2||checked!=5||!root.thermal_denial_observed()||
       session.request_preview(1,4,M::head,E::gzip,post)!=S::posted||
       session.advance(quiet,status.sink())!=D::keep_running||root.thermal_denial_observed()||
       status.calls!=1||!owner.dispatch_available(root)||
       session.advance(quiet,status.sink())!=D::keep_running||
       session.request_status(1,5,M::get,post)!=S::posted||
       session.advance(quiet,status.sink())!=D::keep_running||status.calls!=2||
       status.projection()!=SelectedStatus::stale||
       session.request_loss(post)!=S::loss_posted||checked!=6||
       session.advance(quiet,status.sink())!=D::input_lost||owner.dispatch_available(root)||
       root.owner_available()||!root.inhibited())
        fail("selected raw callback isolation preserves genuine STOP/loss");
    {
        static SelectedRuntimeRoot grant_root;
        SdkNetworkOwnerLoop grant_owner(grant_root,task,1000,5000);
        SelectedRuntimeOwnerSession grant_session(grant_root,grant_owner);
        SelectedStatusObservation observed;
        const auto plain_post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
        bool consumed=false;
        if(grant_session.startup(plain_post,quiet,observed.sink())!=B::ready||
           !grant_owner.request_local_read(grant_root,3)||grant_owner.try_advance().network.state!=NetworkLoopState::waiting||
           grant_session.request_presentation(2,3,plain_post)!=S::invalid||
           grant_session.request_presentation(1,1,plain_post)!=S::replay||
           !grant_owner.consume_local_read(grant_root,3,[&]() noexcept {consumed=true;})||!consumed||
           grant_session.request_loss(plain_post)!=S::loss_posted||
           grant_session.advance(quiet,observed.sink())!=D::input_lost)
            fail("selected refused presentation preserves lower grant");
    }
    std::puts("THERMION_SDK_SELECTED_CALLBACK_ISOLATION PASS");
}

// One borrowed port per turn: no copy, no retained sink, no call on
// priority/read turns. Exercise explicit, mutable and temporary adapters
// against the real SDK owner and the original reentry guard.
[[gnu::noinline]] void selected_presentation_dispatch_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    static SelectedRuntimeRoot root;
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    SelectedRuntimeOwnerSession session(root,owner);
    SelectedStatusObservation status;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto quiet=[](char const*) noexcept {return true;};
    struct Context {unsigned calls{};bool ok{};};
    const SelectedPresentationSink empty{};
    if(session.startup(post,quiet,status.sink())!=B::ready)fail("selected dispatch startup");
    {
        Context ctx{0,true};
        const SelectedPresentationSink direct{&ctx,[](void* context,char const* report) noexcept {
            auto& c=*static_cast<Context*>(context);
            ++c.calls;return c.ok&&report&&*report;
        }};
        if(session.request_presentation(1,3,post)!=S::posted||
           session.advance(direct,status.sink())!=D::keep_running||ctx.calls!=1||
           session.request_status(1,4,thm::WebMethod::get,post)!=S::posted||
           session.advance(direct,status.sink())!=D::keep_running||ctx.calls!=1||status.calls!=2)
            fail("selected dispatch explicit port and read suppression");
    }
    unsigned calls=0;
    struct Mutable {
        unsigned& calls;
        unsigned own{};
        Mutable(unsigned& count) noexcept:calls(count){}
        Mutable(Mutable const&)=delete;
        bool operator()(char const* report) noexcept {++calls;++own;return report&&*report;}
    } mutable_sink(calls);
    if(session.request_presentation(1,5,post)!=S::posted||
       session.advance(mutable_sink,status.sink())!=D::keep_running||mutable_sink.own!=1||calls!=1||
       session.request_presentation(1,6,post)!=S::posted||
       session.advance(Mutable{calls},status.sink())!=D::keep_running||calls!=2||mutable_sink.own!=1)
        fail("selected dispatch original mutable and temporary borrowing");
    // STOP invalidates the previous network observation. Reestablish the
    // quiet owner turn before staging a read: the existing one-shot grant
    // deliberately refuses a read on the first serviced turn after STOP.
    if(session.request_presentation(1,7,post)!=S::posted||!post(owner_stop_bit)||
       session.advance(mutable_sink,status.sink())!=D::keep_running||calls!=2||root.thermal_denial_observed()||
       session.advance(mutable_sink,status.sink())!=D::keep_running||calls!=2)
        fail("selected dispatch STOP priority and observation refresh");
    if(session.request_status(1,8,thm::WebMethod::head,post)!=S::posted||
       session.advance(empty,status.sink())!=D::keep_running||status.calls!=3||
       status.projection()!=SelectedStatus::stale)
        fail("selected dispatch null presentation port does not suppress read");
    if(session.request_presentation(1,9,post)!=S::posted||
       session.advance(empty,status.sink())!=D::refused||root.owner_available()||!root.inhibited()||
       owner.dispatch_available(root)||session.advance(mutable_sink,status.sink())!=D::refused||calls!=2)
        fail("selected dispatch empty port refusal and retirement");
    std::puts("THERMION_SDK_SELECTED_PRESENTATION_DISPATCH PASS");
}

[[gnu::noinline]] void selected_steady_wake_checks(TaskHandle_t task) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;using B=SelectedBootStatus;
    static SelectedRuntimeRoot root;
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    SelectedRuntimeOwnerSession session(root,owner);
    SelectedStatusObservation observed;
    const auto post=[&](std::uint32_t bits) noexcept {return xTaskNotify(task,bits,eSetBits)==pdPASS;};
    const auto present=[](char const*) noexcept {return true;};
    if(session.request_status(1,1,thm::WebMethod::get,post)!=S::invalid||
       session.startup(post,present,observed.sink())!=B::ready||
       session.startup(post,present,observed.sink())==B::ready||observed.calls!=1||
       session.request_status(2,3,thm::WebMethod::get,post)!=S::invalid||session.request_status(1,2,thm::WebMethod::get,post)!=S::replay||
       session.request_status(1,3,thm::WebMethod::get,post)!=S::posted||session.request_status(1,4,thm::WebMethod::get,post)!=S::invalid||
       session.advance(present,observed.sink())!=D::keep_running||observed.calls!=2||
       observed.projection()!=SelectedStatus::mock_denial_observed||
       session.request_status(1,3,thm::WebMethod::get,post)!=S::replay)
        fail("selected steady continuity and one pending identity");
    if(session.request_status(1,4,thm::WebMethod::get,post)!=S::posted||!post(owner_stop_bit)||
       session.advance(present,observed.sink())!=D::keep_running||observed.calls!=2||
       root.thermal_denial_observed()||
       session.advance(present,observed.sink())!=D::keep_running||
       session.request_status(1,5,thm::WebMethod::get,post)!=S::posted||
       session.advance(present,observed.sink())!=D::keep_running||observed.calls!=3||
       observed.projection()!=SelectedStatus::stale||
       session.request_status(1,7,thm::WebMethod::get,post)!=S::loss_posted||
       session.advance(present,observed.sink())!=D::input_lost||observed.calls!=3||
       root.owner_available()||!root.inhibited()||session.request_status(1,6,thm::WebMethod::get,post)!=S::invalid)
        fail("selected steady STOP/stale/gap priority");
    selected_steady_priority_check<owner_input_loss_bit>(task);
    selected_steady_priority_check<16U>(task);
    selected_steady_failure_checks(task);
    std::puts("THERMION_SDK_SELECTED_STEADY_WAKE PASS");
}

[[gnu::noinline]] void preview_loopback_case(){
        static SelectedRuntimeRoot root;
        const auto task=xTaskGetCurrentTaskHandle();
        if(!task)fail("selected loopback SDK task");
        SdkNetworkOwnerLoop loop(root,task,1000,5000);
        const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
            return xTaskNotify(task,bits,eSetBits)==pdPASS;
        },[&]() noexcept {return loop.try_advance();},[&](char const* report) noexcept {
            return selected_runtime_publish(root,report);
        });
        if(boot!=SelectedBootStatus::ready)fail("selected loopback SDK boot");
        unsigned worker_checks=0,worker_failed=0;
        thm::qualification::web_worker_test::serial([&](bool ok,char const* label){
            ++worker_checks;if(!ok){++worker_failed;std::printf("THERMION_WEB_WORKER_FAILURE %s\n",label);}
        });
        std::printf("THERMION_SDK_WEB_TCP_WORKER %u/%u\n",worker_checks-worker_failed,worker_checks);
        if(worker_checks!=23||worker_failed)fail("worker-owned SDK Linux TCP qualification");
        unsigned checks=linux_web_preview_checks(root);
        if(checks!=63)fail("selected low-level loopback web preview");
        // Actual notification owner and web service share a serialized SDK
        // Linux turn. No new task, external socket or target runtime path.
        const auto owner_case=[&](SelectedRuntimeRoot& selected,LinuxPreviewOwnerSignal terminal,
                                  bool normal) noexcept -> unsigned {
            SdkNetworkOwnerLoop owner_loop(selected,task,1000,5000);
            const auto ready=selected_runtime_boot(selected,[&](std::uint32_t bits) noexcept {
                return xTaskNotify(task,bits,eSetBits)==pdPASS;
            },[&]() noexcept {return owner_loop.try_advance();},[&](char const* report) noexcept {
                return selected_runtime_publish(selected,report);
            });
            if(ready!=SelectedBootStatus::ready)return 0;
            struct Context {
                SelectedRuntimeRoot& root;
                SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop;
                TaskHandle_t task;
                LinuxPreviewOwnerTurn handle(NetworkOwnerEventResult const& event) noexcept {
                    const auto disposition=selected_runtime_handle_event(root,event,
                        [&](char const* report) noexcept {return selected_runtime_publish(root,report);});
                    if(disposition!=SelectedOwnerDisposition::keep_running)return LinuxPreviewOwnerTurn::retired;
                    if(event.stop)return LinuxPreviewOwnerTurn::stop;
                    if(!event.display&&event.network.state==NetworkLoopState::waiting)
                        return LinuxPreviewOwnerTurn::idle;
                    return LinuxPreviewOwnerTurn::priority;
                }
            } context{selected,owner_loop,task};
            const LinuxPreviewOwnerPort port{&context,[](void* opaque) noexcept {
                auto& state=*static_cast<Context*>(opaque);
                return state.handle(state.loop.try_advance());
            },[](void* opaque) noexcept {
                auto& state=*static_cast<Context*>(opaque);
                return state.root.thermal_denial_observed()&&
                    state.root.local_web_preview(true,thm::WebMethod::head,false,{}).status()==200;
            },[](void* opaque,NetworkTick wake) noexcept {
                auto& state=*static_cast<Context*>(opaque);
                return state.handle(state.loop.advance_until(wake));
            }};
            const LinuxPreviewOwnerSignalPort signals{&context,[](void* opaque,LinuxPreviewOwnerSignal signal) noexcept {
                auto& state=*static_cast<Context*>(opaque);
                switch(signal){
                case LinuxPreviewOwnerSignal::work:return xTaskNotify(state.task,owner_work_bit,eSetBits)==pdPASS;
                case LinuxPreviewOwnerSignal::stop:return signal_owner_stop(state.task);
                case LinuxPreviewOwnerSignal::input_loss:return xTaskNotify(state.task,
                    owner_input_loss_bit|owner_work_bit|owner_stop_bit,eSetBits)==pdPASS;
                case LinuxPreviewOwnerSignal::invalid:return xTaskNotify(state.task,
                    16U|owner_work_bit|owner_stop_bit|owner_display_bit,eSetBits)==pdPASS;
                }
                return false;
            }};
            return linux_web_preview_owner_checks(selected,port,signals,terminal,normal);
        };
        static SelectedRuntimeRoot owner_stop_root,owner_loss_root,owner_invalid_root;
        checks+=owner_case(owner_stop_root,LinuxPreviewOwnerSignal::stop,true);
        checks+=owner_case(owner_loss_root,LinuxPreviewOwnerSignal::input_loss,false);
        checks+=owner_case(owner_invalid_root,LinuxPreviewOwnerSignal::invalid,false);
        if(checks!=80){
            std::fprintf(stderr,"THERMION_SDK_WEB_LOOPBACK %u/80 FAIL\n",checks);
            fail("selected loopback web owner integration");
        }
        std::puts("THERMION_SDK_WEB_LOOPBACK 80/80 PASS");
        std::fflush(stdout);std::exit(0);
}

// Host browser fixture: one fresh inhibited SDK owner per explicit read.
// The HTTP harness supplies a fixed case, never peer data or device authority.
// PF-03: private inherited stdio channel to an isolated TLS test gateway.
// The gateway is the trusted fixture boundary, not a selected product
// listener. One actual SDK task owns the root for this process lifetime;
// the HTTP route never receives the STOP/quit test-control channel.
[[gnu::noinline]] void product_api_case(){
    const auto* id=std::getenv("THM_PRODUCT_API_BOOT");
    if(!id||!product_api_boot_valid(id))fail("product API identity");
    // Test-only fault selection from the inherited process environment, never
    // from TLS/HTTP or a peer-controlled pipe frame. It affects only the first
    // private request; all production/platform clock calls are unchanged.
    auto const* fault_env=std::getenv("THM_PRODUCT_API_DEADLINE_FAULT");
    const std::string_view fault=fault_env?fault_env:"";
    if(!fault.empty()&&fault!="missing_admission"&&fault!="rollback_before_post"&&
       fault!="expired_sink_start"&&fault!="expired_sink_end"&&
       fault!="missing_before_reply")fail("product API unknown deadline fault");
    enum class Boundary { admission,before_post,sink_start,sink_end,before_reply };
    struct Clock {
        std::uint64_t deadline;
        ProductApiDeadline bound;
        std::string_view fault;
        bool observed_fault{};
        [[nodiscard]] bool valid(Boundary at) noexcept {
            auto now=platform_monotonic_tick();
            if((fault=="missing_admission"&&at==Boundary::admission)||
               (fault=="missing_before_reply"&&at==Boundary::before_reply)){
                observed_fault=true;now={};
            }else if(fault=="rollback_before_post"&&at==Boundary::before_post){
                auto last=bound.last();
                if(!last||*last==0)fail("product API rollback witness clock");
                observed_fault=true;now=*last-1;
            }else if((fault=="expired_sink_start"&&at==Boundary::sink_start)||
                     (fault=="expired_sink_end"&&at==Boundary::sink_end)){
                observed_fault=true;now=deadline;
            }
            return bound.observe(now);
        }
    };
    static SelectedRuntimeRoot root;
    const auto task=xTaskGetCurrentTaskHandle();
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    if(!task||selected_startup_handoff(root,owner,task)!=SelectedBootStatus::ready||
       owner.try_advance().network.state!=NetworkLoopState::waiting||
       !root.inhibited())fail("product API startup");
    if(std::printf("THERMION_PRODUCT_API_READY %s\n",id)<0||std::fflush(stdout)!=0)
        fail("product API ready");
    // Fixed-size envelope + one overflow probe; a malformed private frame
    // retires the owner rather than reading unbounded input or resyncing.
    // Boot, sequence and original deadline precede the bounded HTTP bytes.
    std::array<char,product_api_request_limit*2+73> line{};
    std::array<char,product_api_request_limit+1> request{};
    std::array<char,896> body{};
    std::uint64_t turn=100;
    ProductApiReadSequence read_sequence;
    unsigned attempts=0,dispatches=0,controls=0,posts=0,sink_calls=0,replays=0;
    constexpr char hex[]="0123456789abcdef";
    const auto nibble=[](char c) noexcept -> int {
        if(c>='0'&&c<='9')return c-'0';
        if(c>='a'&&c<='f')return c-'a'+10;
        return -1;
    };
    // SDK Linux task scheduling can interrupt blocking host stdio reads.
    // Use the inherited pipe's descriptor directly: EAGAIN/EINTR are not
    // EOF, and partial frames never dispatch. Fixed idle and frame bounds
    // ensure a vanished gateway cannot strand the serialized owner.
    const int flags=::fcntl(STDIN_FILENO,F_GETFL,0);
    if(flags<0||::fcntl(STDIN_FILENO,F_SETFL,flags|O_NONBLOCK)!=0)
        fail("product API private pipe setup");
    const auto read_frame=[&]() noexcept -> std::optional<std::string_view> {
        const auto start=platform_monotonic_tick();
        if(!start)fail("product API private clock");
        std::size_t count=0;
        while(count<line.size()){
            const auto now=platform_monotonic_tick();
            if(!now||*now<*start||*now-*start>=10000000)
                fail("product API private pipe deadline");
            char ch{};
            const auto got=::read(STDIN_FILENO,&ch,1);
            const int error=errno;
            if(got==1){
                if(ch=='\n')return std::string_view(line.data(),count);
                if(ch=='\0')fail("product API private NUL");
                line[count++]=ch;continue;
            }
            if(got==0){
                if(count!=0)fail("product API partial EOF");
                return {};
            }
            if(error!=EAGAIN&&error!=EWOULDBLOCK&&error!=EINTR)
                fail("product API private read");
            const timespec pause{0,1000000};
            (void)nanosleep(&pause,nullptr);
        }
        fail("product API private frame overflow");
    };
    // Fixture total lifetime is bounded as well as each individual request.
    while(attempts<64){
        const auto input=read_frame();
        if(!input)break;
        auto frame=*input;
        if(frame=="Q")break;
        if(frame=="S"){
            if(++controls!=1)fail("product API duplicate test STOP");
            if(!signal_owner_stop(task)||!owner.try_advance().stop||
               owner.try_advance().network.state!=NetworkLoopState::serviced||
               selected_status(root)!=SelectedStatus::stale)fail("product API local STOP");
            if(std::puts("THERMION_PRODUCT_API_LOCAL_STALE")<0||std::fflush(stdout)!=0)
                fail("product API STOP witness");
            continue;
        }
        // R/U <boot:32> <sequence:16> <deadline:16> <wire:hex>.
        constexpr std::size_t envelope=69;
        if((!frame.starts_with("R ")&&!frame.starts_with("U "))||
           frame.size()<envelope||frame[34]!=' '||frame[51]!=' '||frame[68]!=' '||
           (frame.size()-envelope)%2||(frame.size()-envelope)/2>request.size())
            fail("product API private framing");
        const bool admitted=frame.starts_with("R ");
        const auto boot=frame.substr(2,32);
        const auto number=[&](std::string_view field) noexcept {
            std::uint64_t value=0;
            for(char c:field){
                const int digit=nibble(c);
                if(digit<0)fail("product API private number");
                value=(value<<4)|static_cast<unsigned>(digit);
            }
            return value;
        };
        const auto sequence=number(frame.substr(35,16));
        const auto deadline=number(frame.substr(52,16));
        const bool sequence_valid=read_sequence.consume(boot,id,sequence);
        frame.remove_prefix(envelope);
        const auto length=frame.size()/2;
        for(std::size_t j=0;j<length;++j){
            const int high=nibble(frame[j*2]),low=nibble(frame[j*2+1]);
            if(high<0||low<0)fail("product API private hex");
            request[j]=static_cast<char>(high*16+low);
        }
        ++attempts;
        const auto parsed=product_api_request({request.data(),length},id,admitted);
        Clock clock{deadline,ProductApiDeadline{deadline},attempts==1?fault:std::string_view{}};
        unsigned code=!sequence_valid?403:(clock.valid(Boundary::admission)?parsed.code:503);
        std::size_t size=0;
        unsigned posted=0,called=0,replay_refused=0;
        // Re-check before posting an owner turn; do not renew the deadline.
        if(code==200&&!clock.valid(Boundary::before_post))code=503;
        if(code==200){
            ++turn;
            if(!owner.request_local_read(root,turn)||
               owner.try_advance().network.state!=NetworkLoopState::waiting)
                fail("product API owner turn");
            posted=1;++posts;
            struct Context {
                char const* boot;
                ProductApiRoute route;
                std::array<char,896>& body;
                Clock& clock;
                std::size_t size{};
                unsigned calls{};
                bool expired{};
            } context{id,parsed.route,body,clock};
            const SelectedStatusSink sink{&context,[](void* ptr,SelectedStatusResponse const& r) noexcept {
                auto& c=*static_cast<Context*>(ptr);
                ++c.calls;
                if(!c.clock.valid(Boundary::sink_start)){
                    c.expired=true;return false;
                }
                if(r.status()!=200||r.content_type()!="application/json"||
                   r.cache_control()!="no-store"||r.body().empty()||
                   r.body().size()>512||r.content_length()!=r.body().size())return false;
                // The existing selected root is unconfigured. Do not
                // substitute PF-02's separate NVS fixture for this root's
                // absent configuration, nor make absent readings zero.
                const char* format=c.route==ProductApiRoute::status?
                    "{\"schema\":1,\"scope\":\"isolated_sdk_linux\",\"boot\":{\"fixture_id\":\"%s\",\"sequence\":1},\"config\":{\"generation\":null,\"state\":\"unavailable\"},\"status\":%.*s}":
                    "{\"schema\":1,\"scope\":\"isolated_sdk_linux\",\"boot\":{\"fixture_id\":\"%s\",\"sequence\":1},\"config\":{\"generation\":null,\"state\":\"unavailable\"},\"capabilities\":{\"status\":\"read_only\",\"methods\":[\"GET\",\"HEAD\"],\"product_listener\":false,\"mutation\":false,\"physical_acceptance\":false}}";
                const int count=c.route==ProductApiRoute::status?
                    std::snprintf(c.body.data(),c.body.size(),format,c.boot,
                        static_cast<int>(r.body().size()),r.body().data()):
                    std::snprintf(c.body.data(),c.body.size(),format,c.boot);
                if(count<=0||static_cast<std::size_t>(count)>=c.body.size())return false;
                if(!c.clock.valid(Boundary::sink_end)){
                    c.expired=true;return false;
                }
                c.size=static_cast<std::size_t>(count);
                return true;
            }};
            constexpr std::string_view actual="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
            const auto delivery=thm_selected_status_request_probe(root,owner,true,actual,turn,sink);
            if(context.calls!=1||
               thm_selected_status_request_probe(root,owner,true,actual,turn,sink)!=SelectedStatusDelivery::refused||
               context.calls!=1||!root.inhibited())fail("product API one-shot delivery");
            called=context.calls;sink_calls+=called;replay_refused=1;++replays;
            if(context.expired){
                if(delivery!=SelectedStatusDelivery::sink_failed)fail("product API expired sink");
                code=503;
            }else if(delivery!=SelectedStatusDelivery::delivered)fail("product API owner delivery");
            else if(!clock.valid(Boundary::before_reply))code=503;
            else size=context.size;
        }
        // Actual owner effects are separate from successful private bodies.
        // A failed sink consumes the one-shot request; the replay above must
        // refuse even when the response is discarded.
        if((attempts==1&&!fault.empty()&&!clock.observed_fault)||!root.inhibited()||
           std::printf("THERMION_PRODUCT_API_TURN posted=%u sink_calls=%u replay_refused=%u fault=%u inhibited=1\n",
               posted,called,replay_refused,clock.observed_fault?1U:0U)<0)
            fail("product API turn evidence");
        // The evidence line itself is not a reply and cannot renew time.
        if(code==200&&!clock.valid(Boundary::before_reply)){code=503;size=0;}
        if(code==200)++dispatches;
        if(std::printf("THERMION_PRODUCT_API_REPLY %u %zu ",code,size)<0)
            fail("product API reply header");
        if(code==200&&parsed.method==thm::WebMethod::get){
            for(std::size_t j=0;j<size;++j){
                const auto b=static_cast<unsigned char>(body[j]);
                if(std::putchar(hex[b>>4])==EOF||std::putchar(hex[b&15U])==EOF)
                    fail("product API reply encoding");
            }
        }else if(std::putchar('-')==EOF)fail("product API empty reply");
        if(std::putchar('\n')==EOF||std::fflush(stdout)!=0)fail("product API reply trailer");
    }
    const bool inhibited=root.inhibited();
    root.close();
    if(!inhibited||root.owner_available()||
       std::printf("THERMION_PRODUCT_API_SUMMARY attempts=%u dispatches=%u posts=%u sink_calls=%u replays_refused=%u retired=1 inhibited=1\n",
          attempts,dispatches,posts,sink_calls,replays)<0||std::fflush(stdout)!=0)
        fail("product API teardown");
    std::exit(0);
}

[[gnu::noinline]] void product_ui_case(char const* mode){
    static SelectedRuntimeRoot root;
    const auto task=xTaskGetCurrentTaskHandle();
    SdkNetworkOwnerLoop owner(root,task,1000,5000);
    const bool unavailable=std::strcmp(mode,"product_ui_unavailable")==0;
    const bool stale=std::strcmp(mode,"product_ui_stale")==0;
    const bool asset=std::strcmp(mode,"product_ui_asset")==0;
    if(!task||(!unavailable&&!stale&&!asset&&std::strcmp(mode,"product_ui_observed")!=0))
        fail("product UI fixture case");
    if(unavailable){
        if(root.local_stop()!=thm::LocalStopStatus::delivered_mock||
           owner.try_advance().network.state!=NetworkLoopState::serviced)
            fail("product UI unavailable owner startup");
    }else{
        if(selected_startup_handoff(root,owner,task)!=SelectedBootStatus::ready||
           owner.try_advance().network.state!=NetworkLoopState::waiting)
            fail("product UI observed owner startup");
        if(stale){
            if(!signal_owner_stop(task)||!owner.try_advance().stop||
               owner.try_advance().network.state!=NetworkLoopState::serviced)
                fail("product UI stale owner STOP");
        }
    }
    const auto expected=unavailable?SelectedStatus::unavailable:stale?SelectedStatus::stale:SelectedStatus::mock_denial_observed;
    if(!root.inhibited()||selected_status(root)!=expected)fail("product UI fixture scope");
    if(asset){
        const auto plan=root.local_web_preview(true,thm::WebMethod::get,true,"gzip");
        if(plan.status()!=200||!plan.send_body()||plan.content_length()>8192)fail("product UI asset plan");
        if(std::printf("THERMION_PRODUCT_UI_GZIP ")<0)fail("product UI asset header");
        constexpr char hex[]="0123456789abcdef";
        std::array<char,1024> encoded{};
        for(std::size_t offset=0;offset<plan.content_length();){
            const auto chunk=plan.chunk(offset,512);
            if(chunk.empty()||chunk.size()>encoded.size()/2)fail("product UI asset chunk");
            for(std::size_t i=0;i<chunk.size();++i){
                encoded[i*2]=hex[chunk[i]>>4];encoded[i*2+1]=hex[chunk[i]&15U];
            }
            if(std::fwrite(encoded.data(),1,chunk.size()*2,stdout)!=chunk.size()*2)
                fail("product UI asset output");
            offset+=chunk.size();
        }
        if(std::puts("")<0)fail("product UI asset trailer");
    }else{
        constexpr std::uint64_t id=100;
        constexpr std::string_view wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
        if(!owner.request_local_read(root,id)||owner.try_advance().network.state!=NetworkLoopState::waiting)
            fail("product UI status owner turn");
        struct Context{SelectedStatus expected;unsigned calls{};} context{expected};
        const SelectedStatusSink sink{&context,[](void* opaque,SelectedStatusResponse const& response) noexcept {
            auto& c=*static_cast<Context*>(opaque);++c.calls;
            return response.status()==200&&response.projection()==c.expected&&
                response.content_type()=="application/json"&&response.cache_control()=="no-store"&&
                !response.body().empty()&&response.body().size()<=512&&response.content_length()==response.body().size()&&
                std::printf("THERMION_PRODUCT_UI_OWNER_JSON %.*s\n",static_cast<int>(response.body().size()),response.body().data())>=0;
        }};
        if(thm_selected_status_request_probe(root,owner,true,wire,id,sink)!=SelectedStatusDelivery::delivered||
           context.calls!=1||thm_selected_status_request_probe(root,owner,true,wire,id,sink)!=SelectedStatusDelivery::refused||context.calls!=1)
            fail("product UI one-shot owner outcome");
        SelectedLocalPanel panel;
        if(!selected_runtime_publish_local_panel(root,panel,expected)||
           !panel.open(SelectedLocalPage::settings)||panel.refresh()!=thm::ConfigStatus::unavailable||
           !selected_runtime_publish_local_panel(root,panel,expected)||!root.inhibited())
            fail("product UI local parity");
        std::puts("THERMION_PRODUCT_UI_OWNER exact_once=1 replay_refused=1 local_parity=1 inhibited=1");
    }
    root.close();
    if(std::fflush(stdout)!=0||std::ferror(stdout))fail("product UI fixture output");
    std::exit(0);
}

[[gnu::noinline]] void selected_boot_case(){
        static SelectedRuntimeRoot selected;
        const auto task=xTaskGetCurrentTaskHandle();
        if(!task)fail("selected SDK task");
        SdkNetworkOwnerLoop loop(selected,task,1000,5000);
        // The actual SDK profile must never bypass task identity through the
        // generic host loop. This constraint is checked at compile time.
        static_assert([]<class Owner>() constexpr {
            return !requires(SelectedRuntimeRoot& root,Owner& owner) {
                root.local_status_api(owner,true,thm::WebMethod::get,1,SelectedStatusSink{});
            };
        }.template operator()<NetworkOwnerLoop<SelectedRuntimeRoot>>());
        SdkNetworkOwnerLoop wrong_task(selected,nullptr,1000,5000);
        if(wrong_task.advance().network.state!=NetworkLoopState::invalid)
            fail("selected SDK invalid task");
        auto post=[&](std::uint32_t value) noexcept {
            return xTaskNotify(task,value,eSetBits)==pdPASS;
        };
        const auto boot=selected_startup_handoff(selected,loop,task);
        const auto idle=loop.try_advance();
        if(boot!=SelectedBootStatus::ready||!selected.inhibited()||
           idle.network.state!=NetworkLoopState::waiting||!selected_runtime_event_ok(idle))
            fail("selected runtime boot");
        if(!selected.providers_unavailable())fail("selected unavailable board providers");
        const auto preview=selected.local_web_preview(true,thm::WebMethod::get,true,"gzip");
        const auto head=selected.local_web_preview(true,thm::WebMethod::head,false,{});
        const auto denied=selected.local_web_preview(false,thm::WebMethod::get,false,{});
        if(preview.status()!=200||!preview.send_body()||preview.content_length()<2||
           preview.chunk(0,512).size()<2||preview.chunk(0,512)[0]!=0x1f||
           preview.chunk(0,512)[1]!=0x8b||head.status()!=200||head.send_body()||
           head.content_length()!=preview.content_length()||!head.chunk(0,512).empty()||
           denied.status()!=403||!denied.chunk(0,512).empty())
            fail("selected static web preview");
        if(!selected.thermal_denial_observed())fail("selected thermal denial");
        // The exact selected root presents four read-only software pages with
        // the same status disposition as the web response. No physical input
        // or persistence provider is admitted into the selected composition.
        unsigned panel_checks=0;
        local_panel_test::run([&](bool ok,char const* label){
            if(!ok)fail(label);
            ++panel_checks;
        });
        SelectedLocalPanel local_panel;
        constexpr SelectedLocalPage pages[]{SelectedLocalPage::overview,SelectedLocalPage::identity,
            SelectedLocalPage::diagnostics,SelectedLocalPage::settings};
        for(auto page:pages){
            if(!local_panel.open(page)||!selected_runtime_publish_local_panel(selected,local_panel,SelectedStatus::mock_denial_observed))
                fail("actual selected local page publication");
            ++panel_checks;
        }
        if(local_panel.refresh()!=thm::ConfigStatus::unavailable||local_panel.confirmed()||
           !selected.owner_available()||!selected.inhibited())fail("selected local settings scope");
        ++panel_checks;
        std::printf("THERMION_SDK_SELECTED_LOCAL_PANEL %u/%u\n",panel_checks,42U);
        unsigned application_checks=0;
        application_test::run([&](bool ok,char const* label){
            if(!ok)fail(label);
            ++application_checks;
        });
        std::printf("THERMION_SDK_SELECTED_APPLICATION %u/%u\n",application_checks,23U);
        unsigned connectivity_checks=0;
        connectivity_test::run([&](bool ok,char const* label){
            if(!ok)fail(label);
            ++connectivity_checks;
        });
        std::printf("THERMION_SDK_SELECTED_CONNECTIVITY %u/%u\n",connectivity_checks,31U);

        const auto emit_status=[](SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& owner,
                                  SelectedStatus expected,char const* label,std::uint64_t id=0) noexcept {
            const auto read=[&](bool approved,std::string_view wire) noexcept {
                if(!owner.request_local_read(root,++id))fail("selected status request post");
                const auto event=owner.try_advance();
                if(event.stop||event.display||event.network.state!=NetworkLoopState::waiting||
                   event.network.wake||!selected_runtime_event_ok(event))
                    fail("selected status quiet owner turn");
                return capture_status_probe(root,owner,approved,wire,id);
            };
            constexpr std::string_view get_wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
            constexpr std::string_view head_wire="HEAD /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
            constexpr std::string_view write_wire="POST /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
            const auto head=read(true,head_wire);
            if(head.status()!=200||head.projection()!=expected||!head.content_length()||!head.body().empty())
                fail("selected shared status HEAD");
            const auto head_length=head.content_length();
            const auto denied=read(false,get_wire);
            if(denied.status()!=403||!denied.body().empty()||denied.content_length())
                fail("selected denied status");
            const auto write=read(true,write_wire);
            if(write.status()!=405||write.allow()!="GET, HEAD"||!write.body().empty()||write.content_length())
                fail("selected unsupported status");
            const auto invalid=read(true,"GET /status HTTP/1.1\r\nHost: thermion.local\r\n");
            if(invalid.status()!=400||!invalid.body().empty()||
               capture_status_probe(root,owner,true,get_wire,id).status()!=403)
                fail("selected malformed status envelope");
            // Publish the GET body in the very turn which admitted it.
            // Retain only HEAD metadata for the comparison across turns.
            if(!owner.request_local_read(root,++id)||
               owner.try_advance().network.state!=NetworkLoopState::waiting)
                fail("selected GET publication turn");
            struct GetContext {
                SelectedStatus expected;
                std::size_t length;
                char const* label;
                unsigned calls{};
            } context{expected,head_length,label};
            const SelectedStatusSink sink{&context,[](void* opaque,SelectedStatusResponse const& get) noexcept {
                auto& c=*static_cast<GetContext*>(opaque);++c.calls;
                if(get.status()!=200||get.projection()!=c.expected||get.content_type()!="application/json"||
                   get.cache_control()!="no-store"||get.body().empty()||get.body().size()>512||
                   get.content_length()!=get.body().size()||c.length!=get.content_length())return false;
                return std::printf("THERMION_SDK_SELECTED_STATUS_JSON %s %.*s\n",c.label,
                    static_cast<int>(get.body().size()),get.body().data())>=0&&std::fflush(stdout)==0;
            }};
            if(thm_selected_status_request_probe(root,owner,true,get_wire,id,sink)!=SelectedStatusDelivery::delivered||
               context.calls!=1)fail("selected shared status sink");
            if(capture_status_probe(root,owner,true,get_wire,id).status()!=403)
                fail("selected status repeated read");
        };
        if(capture_status_api(selected,wrong_task,true,thm::WebMethod::get).status()!=403)
            fail("selected status foreign task");
        // Startup-to-steady presentation takes sequence 3; the status read
        // consumes 4 and preview metadata consumes 5. Start the separate envelope fixture later.
        emit_status(selected,loop,SelectedStatus::mock_denial_observed,"observed",5);
        static SelectedRuntimeRoot never_observed;
        if(never_observed.local_stop()!=thm::LocalStopStatus::delivered_mock)
            fail("selected unavailable status STOP");
        SdkNetworkOwnerLoop never_loop(never_observed,task,1000,5000);
        if(capture_status_api(never_observed,never_loop,true,thm::WebMethod::get).status()!=403||
           never_loop.try_advance().network.state!=NetworkLoopState::serviced)
            fail("selected status uninitialized owner");
        emit_status(never_observed,never_loop,SelectedStatus::unavailable,"unavailable");
        if(!selected_runtime_publish(never_observed,selected_runtime_unavailable_report)||
           selected_runtime_publish(never_observed,selected_runtime_stale_report))
            fail("never-observed local status eligibility");
        never_observed.close();
        // Direct calls to the actual shared stdio sink, not a fake callback.
        // A foreign report or null pointer must be refused before any output.
        if(selected_runtime_publish(selected,"THERMION incorrect diagnostic report")||
           selected_runtime_publish(selected,nullptr)||!selected.owner_available()||!selected.inhibited())
            fail("selected concrete report scope");
        // Exact SDK owner STOP invalidates prior evaluated evidence. Use
        // a separate root to retain the ordinary boot/steady-state tests.
        static SelectedRuntimeRoot evidence_root;
        SdkNetworkOwnerLoop evidence_loop(evidence_root,task,1000,5000);
        unsigned safety_checks=0;
        const auto safety_check=[&](bool ok,char const* reason){if(!ok)fail(reason);++safety_checks;};
        using selected_safety_regression::Phase;
        selected_safety_regression::inspect(evidence_root,Phase::missing,safety_check);
        const auto evidence_boot=selected_runtime_boot(evidence_root,post,
            [&]() noexcept {return evidence_loop.try_advance();},[](char const* token) noexcept {
                return token==selected_runtime_boot_report;
            });
        if(evidence_boot!=SelectedBootStatus::ready||!selected_web_preview_size(evidence_root)||
           selected_runtime_publish(evidence_root,selected_runtime_unavailable_report)||
           selected_runtime_publish(evidence_root,selected_runtime_stale_report)||
           !signal_owner_stop(task))fail("selected evidence setup");
        selected_safety_regression::inspect(evidence_root,Phase::observed_mock,safety_check);
        const auto safety_stop=evidence_loop.advance();
        safety_check(safety_stop.stop==thm::LocalStopStatus::delivered_mock,"S12 local STOP mock witness");
        if(selected_runtime_handle_event(evidence_root,safety_stop,[](char const*) noexcept {return false;})
              !=SelectedOwnerDisposition::keep_running||evidence_root.thermal_denial_observed()||
           selected_web_preview_size(evidence_root)||selected_runtime_publish(evidence_root,selected_runtime_boot_report)||
           !signal_owner_display(task))fail("selected evidence invalidation");
        if(capture_status_api(evidence_root,evidence_loop,true,thm::WebMethod::get).status()!=403)
            fail("selected status STOP invalidation");
        if(selected_runtime_publish(evidence_root,selected_runtime_unavailable_report))
            fail("selected stale cannot report never-observed evidence");
        const auto first_after_stop=evidence_loop.advance();
        if(first_after_stop.network.state!=NetworkLoopState::serviced||first_after_stop.display||
           selected_runtime_handle_event(evidence_root,first_after_stop,[](char const*) noexcept {return false;})
               !=SelectedOwnerDisposition::keep_running)fail("selected evidence network priority");
        const auto unavailable_display=evidence_loop.advance();
        if(!unavailable_display.display||
           selected_runtime_handle_event(evidence_root,unavailable_display,[&](char const* token) noexcept {
              return token==selected_runtime_stale_report&&selected_runtime_publish(evidence_root,token);
           })!=SelectedOwnerDisposition::keep_running||!evidence_root.owner_available()||
           evidence_root.thermal_denial_observed())fail("selected evidence unavailable publication");
        selected_safety_regression::inspect(evidence_root,Phase::invalidated,safety_check);
        emit_status(evidence_root,evidence_loop,SelectedStatus::stale,"stale");
        if(evidence_loop.try_advance().network.state!=NetworkLoopState::waiting)
            fail("selected status closing quiet turn");
        evidence_root.close();
        selected_safety_regression::inspect(evidence_root,Phase::retired,safety_check);
        const auto closed_status=capture_status_api(evidence_root,evidence_loop,true,thm::WebMethod::get);
        if(closed_status.status()!=403||!closed_status.body().empty()||closed_status.content_length()||
           selected_runtime_publish(evidence_root,selected_runtime_stale_report))
            fail("retired status publication");
        if(safety_checks!=13)fail("S12 safety regression count");
        std::puts("THERMION_LOCAL_SAFETY_REGRESSION 13/13 PASS");
        // Real notification slot, bounded one-use owner identity. Test
        // distinct roots to avoid mutating the selected boot witness.
        {
            static SelectedRuntimeRoot read_root;
            SdkNetworkOwnerLoop read_loop(read_root,task,1000,5000);
            if(read_root.local_stop()!=thm::LocalStopStatus::delivered_mock||
               read_loop.try_advance().network.state!=NetworkLoopState::serviced)
                fail("selected status identity setup");
            constexpr std::string_view wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
            const auto denied=[&](std::uint64_t id){
                return capture_status_probe(read_root,read_loop,true,wire,id).status()==403;
            };
            if(!post(owner_status_read_bit)||read_loop.try_advance().network.state!=NetworkLoopState::waiting||
               !denied(1)||!read_loop.request_local_read(read_root,1)||
               read_loop.advance().network.state!=NetworkLoopState::waiting||
               capture_status_probe(read_root,read_loop,true,wire,1).status()!=200||!denied(1))
                fail("selected actual status notification one-use");
            if(!read_loop.request_local_read(read_root,2)||!read_loop.request_local_read(read_root,3)||
               read_loop.try_advance().network.state!=NetworkLoopState::waiting||!denied(2)||!denied(3)||
               !read_loop.request_local_read(read_root,4)||read_loop.request_local_read(read_root,4)||
               read_loop.try_advance().network.state!=NetworkLoopState::waiting||!denied(4))
                fail("selected status supersession/replay");
            if(!read_loop.request_local_read(read_root,5)||!signal_owner_stop(task)||!read_loop.try_advance().stop||
               !denied(5)||read_loop.try_advance().network.state!=NetworkLoopState::serviced||
               read_loop.request_local_read(read_root,5)||
               !read_loop.request_local_read(read_root,6)||!signal_owner_input_loss(task)||
               read_loop.try_advance().network.state!=NetworkLoopState::input_lost||!denied(6))
                fail("selected status STOP/loss precedence");
            static SelectedRuntimeRoot invalid_read_root;
            SdkNetworkOwnerLoop invalid_read(invalid_read_root,task,1000,5000);
            if(invalid_read.try_advance().network.state!=NetworkLoopState::serviced||
               !invalid_read.request_local_read(invalid_read_root,1)||!post(16U|owner_status_read_bit)||
               invalid_read.try_advance().network.state!=NetworkLoopState::notification_invalid||
               capture_status_probe(invalid_read_root,invalid_read,true,wire,1).status()!=403)
                fail("selected status invalid notification precedence");
        }
        selected_startup_failure_checks(task);
        selected_mixed_input_checks(task);
        selected_steady_wake_checks(task);
        selected_mixed_steady_checks(task);
        selected_session_reentry_checks(task);
        selected_session_revocation_checks(task);
        selected_session_typed_read_checks(task);
        selected_session_preview_metadata_checks(task);
        selected_handoff_delivery_checks(task);
        selected_callback_isolation_checks(task);
        selected_presentation_dispatch_checks(task);
        // Real SDK notification slot: reentry must not take a STOP
        // queued while the trusted synchronous sink was executing.
        {
            static SelectedRuntimeRoot sink_root;
            SdkNetworkOwnerLoop sink_loop(sink_root,task,1000,5000);
            if(sink_root.local_stop()!=thm::LocalStopStatus::delivered_mock||
               sink_loop.try_advance().network.state!=NetworkLoopState::serviced||
               !sink_loop.request_local_read(sink_root,1)||
               sink_loop.try_advance().network.state!=NetworkLoopState::waiting)
                fail("selected status sink setup");
            struct SinkContext {
                SelectedRuntimeRoot& root;
                SdkNetworkOwnerLoop<SelectedRuntimeRoot>& owner;
                TaskHandle_t task;
                unsigned calls{};
            } context{sink_root,sink_loop,task};
            const SelectedStatusSink sink{&context,[](void* opaque,SelectedStatusResponse const& response) noexcept {
                auto& c=*static_cast<SinkContext*>(opaque);++c.calls;
                return response.status()==200&&!response.body().empty()&&signal_owner_stop(c.task)&&
                    c.owner.try_advance().network.state==NetworkLoopState::invalid&&
                    c.owner.advance().network.state==NetworkLoopState::invalid&&
                    !c.owner.request_local_read(c.root,2)&&
                    capture_status_api(c.root,c.owner,true,thm::WebMethod::get,1).calls==0;
            }};
            constexpr std::string_view wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
            if(thm_selected_status_request_probe(sink_root,sink_loop,true,wire,1,sink)!=SelectedStatusDelivery::delivered||
               context.calls!=1||!sink_loop.try_advance().stop||
               sink_loop.try_advance().network.state!=NetworkLoopState::serviced||
               thm_selected_status_request_probe(sink_root,sink_loop,true,wire,1,sink)!=SelectedStatusDelivery::refused||
               context.calls!=1||!sink_loop.request_local_read(sink_root,2)||
               sink_loop.try_advance().network.state!=NetworkLoopState::waiting)
                fail("selected status nonreentrant sink");
            const SelectedStatusSink failure{&context,[](void* opaque,SelectedStatusResponse const&) noexcept {
                ++static_cast<SinkContext*>(opaque)->calls;return false;
            }};
            if(thm_selected_status_request_probe(sink_root,sink_loop,true,wire,2,failure)!=SelectedStatusDelivery::sink_failed||
               sink_root.owner_available()||!sink_root.inhibited()||context.calls!=2||
               thm_selected_status_request_probe(sink_root,sink_loop,true,wire,2,sink)!=SelectedStatusDelivery::refused||
               context.calls!=2)
                fail("selected status sink failure retirement");
        }
        std::puts("THERMION_SDK_SELECTED_STATUS_DELIVERY_WITNESS borrowed=1 exact_once=1 reentry_refused=1 stop_preserved=1 failed_sink_retired=1");
        std::puts("THERMION_SDK_SELECTED_STATUS_IDENTITY_WITNESS explicit=1 one_use=1 naked_refused=1 replay_refused=1 superseded=1 stop=1 loss=1 invalid=1");
        std::puts("THERMION_SDK_SELECTED_STATUS_RETAINED_ENTRY PASS");
        std::puts("THERMION_SDK_SELECTED_STATUS_REQUEST_ENVELOPE PASS");
        std::puts("THERMION_SDK_SELECTED_STATUS_OWNER_GATE PASS");
        std::puts("THERMION_SDK_SELECTED_STATUS_PROJECTION PASS");
        std::puts("THERMION_SDK_SELECTED_EVIDENCE_INVALIDATION PASS");
        std::puts("THERMION_SDK_SELECTED_REPORT_SCOPE PASS");
        std::puts("THERMION_SDK_SELECTED_THERMAL_DENIAL PASS");
        std::puts("THERMION_SDK_SELECTED_BOARD_UNAVAILABLE PASS");
        if(!signal_owner_display(task))fail("selected SDK display post");
        const auto prior_display=loop.advance();
        unsigned reports=0;
        auto sink=[&](char const* report) noexcept {
            ++reports;return selected_runtime_publish(selected,report);
        };
        if(selected_runtime_handle_event(selected,prior_display,sink)!=SelectedOwnerDisposition::keep_running||reports!=1)
            fail("selected live presentation");
        // Real Linux stdio failure, not a synthetic rejecting callback.
        // Use a distinct inhibited root; the healthy selected root above
        // remains live to witness a latched stream error after restoration.
        static SelectedRuntimeRoot sink_fault;
        NetworkOwnerLoop sink_loop(sink_fault,1000,5000);
        if(sink_loop.local_stop()!=thm::LocalStopStatus::delivered_mock||
           sink_loop.dispatch().state!=NetworkLoopState::serviced)
            fail("selected sink fault setup");
        const auto fault_display=sink_loop.dispatch_notifications(owner_display_bit);
        if(!fault_display.display||!selected_runtime_event_ok(fault_display)||
           !sink_fault.owner_available()||!sink_fault.inhibited()||std::fflush(stdout)!=0)
            fail("selected sink fault valid presentation");
        const int fd=::fileno(stdout);
        const int saved=::dup(fd);
        const int full=::open("/dev/full",O_WRONLY);
        if(fd<0||saved<0||full<0||::dup2(full,fd)!=fd||::close(full)!=0)
            fail("selected sink fault redirection");
        unsigned failed_reports=0;
        const auto rejected=selected_runtime_handle_event(sink_fault,fault_display,
            [&](char const* report) noexcept {
                ++failed_reports;return selected_runtime_publish(sink_fault,report);
            });
        const bool stream_failed=std::ferror(stdout)!=0;
        // Restore the captured pipe before emitting any test evidence.
        if(::dup2(saved,fd)!=fd||::close(saved)!=0)
            fail("selected sink fault restoration");
        const bool sticky_refused=!selected_runtime_publish(selected,selected_runtime_boot_report);
        std::clearerr(stdout); // Test harness only; production does not recover.
        if(rejected!=SelectedOwnerDisposition::refused||failed_reports!=1||!stream_failed||
           !sticky_refused||sink_fault.owner_available()||!sink_fault.inhibited()||
           sink_fault.poll_network_turn().wifi!=WifiConnectionState::closed||
           selected_web_preview_size(sink_fault)||!selected.owner_available()||!selected.inhibited())
            fail("selected real sink failure retirement");
        std::puts("THERMION_SDK_SELECTED_PUBLICATION_FAILURE PASS");
        // Actual FreeRTOS task notifications in the SDK Linux profile;
        // still no hardware input or physical STOP claim.
        SelectedLocalInputStream input(1);
        if(input.presentation(1,1,post)!=SelectedInputStatus::posted||
           input.presentation(1,3,post)!=SelectedInputStatus::loss_posted)
            fail("selected input loss post");
        if(!post(owner_stop_bit|owner_work_bit))fail("selected SDK coalesced post");
        const auto loss=loop.advance();
        if(selected_runtime_handle_event(selected,loss,sink)!=SelectedOwnerDisposition::input_lost||reports!=1||
           loss.network.state!=NetworkLoopState::input_lost||loss.network.turn||
           loss.network.wake||loss.stop||loss.display||!selected.inhibited()||
           !signal_owner_display(task)||loop.advance().network.state!=NetworkLoopState::input_lost||
           selected.poll_network_turn().wifi!=WifiConnectionState::closed)
            fail("selected input loss dispatch");
        if(selected.owner_available()||selected.thermal_denial_observed()||
           selected_runtime_present(selected,prior_display,sink)!=SelectedPresentationStatus::invalid_event||reports!=1)
            fail("selected retired presentation");
        // Independent selected root: verify malformed reserved bits do
        // not publish a coalesced presentation or a false STOP receipt.
        static SelectedRuntimeRoot malformed;
        SdkNetworkOwnerLoop malformed_loop(malformed,task,1000,5000);
        if(malformed_loop.try_advance().network.state!=NetworkLoopState::serviced)
            fail("selected malformed notification initial turn");
        if(!post(16U|owner_work_bit|owner_stop_bit|owner_display_bit))
            fail("selected malformed SDK post");
        const auto invalid=malformed_loop.advance();
        if(selected_runtime_handle_event(malformed,invalid,sink)!=SelectedOwnerDisposition::notification_invalid||reports!=1||
           invalid.network.state!=NetworkLoopState::notification_invalid||
           invalid.network.turn||invalid.network.wake||invalid.stop||invalid.display||
           malformed.owner_available()||!malformed.inhibited()||
           !signal_owner_display(task)||
           malformed_loop.advance().network.state!=NetworkLoopState::notification_invalid||
           malformed.poll_network_turn().wifi!=WifiConnectionState::closed)
            fail("selected malformed notification retirement");
        if(malformed.local_web_preview(true,thm::WebMethod::get,false,{}).status()!=403||
           selected_web_preview_size(malformed))
            fail("selected retired web preview");
        // Exercise the actual root and shared target disposition on SDK
        // Linux. Inject the cooperative wait-clock failure, not a physical
        // clock fault or an SDK timer replacement.
        static SelectedRuntimeRoot clock_fault;
        NetworkOwnerLoop clock_loop(clock_fault,1000,5000);
        if(clock_loop.dispatch().state!=NetworkLoopState::serviced||
           clock_loop.observe_wait_clock(std::nullopt))
            fail("selected clock fault setup");
        const auto clock_event=clock_loop.dispatch_notifications(owner_stop_bit|owner_work_bit|owner_display_bit);
        if(selected_runtime_handle_event(clock_fault,clock_event,sink)!=SelectedOwnerDisposition::clock_failed||
           clock_fault.owner_available()||!clock_fault.inhibited()||reports!=1||
           clock_fault.poll_network_turn().wifi!=WifiConnectionState::closed||
           selected_web_preview_size(clock_fault)||
           selected_runtime_publish(clock_fault,selected_runtime_boot_report))
            fail("selected clock fault disposition");
        std::puts("THERMION_SDK_SELECTED_CLOCK_FAILED PASS");
        // Isolated finite wait witness: a synthetic admitted turn supplies
        // a real monotonic deadline. No network, task creation or new lane.
        // A sub-tick early wake is valid; never expose a prior serviced turn.
        struct WaitWitness {
            unsigned polls{},stops{},closes{};
            CandidateNetworkTurn poll_network_turn() noexcept {
                ++polls;CandidateNetworkTurn turn{};turn.wifi=WifiConnectionState::admitted;return turn;
            }
            thm::LocalStopStatus local_stop() noexcept {++stops;return thm::LocalStopStatus::delivered_mock;}
            CandidateLocalDisplay local_dashboard() noexcept {return {};}
            void close() noexcept {++closes;}
        } witness;
        SdkNetworkOwnerLoop finite(witness,task,100000,100000);
        const auto initial=finite.try_advance();
        if(initial.network.state!=NetworkLoopState::serviced||!initial.network.wake||
           !initial.network.turn||witness.polls!=1)fail("SDK finite wait initial");
        const auto waited=finite.advance();
        if(waited.stop||waited.display||!waited.network.wake||witness.closes||
           (waited.network.state==NetworkLoopState::waiting?
            (waited.network.turn.has_value()||witness.polls!=1):
            (waited.network.state!=NetworkLoopState::serviced||!waited.network.turn||witness.polls!=2)))
            fail("SDK finite wait disposition");
        if(!post(owner_stop_bit|owner_display_bit|owner_work_bit))fail("SDK finite STOP post");
        const auto stopped=finite.advance();
        if(!stopped.stop||*stopped.stop!=thm::LocalStopStatus::delivered_mock||
           stopped.display||stopped.network.turn||stopped.network.wake||witness.stops!=1)
            fail("SDK finite STOP priority");
        // An actual SDK notification with a zero payload must retire the
        // owner, unlike the preceding genuine finite wait timeout.
        const auto polls_before_empty=witness.polls;
        if(!post(0U))fail("SDK empty notification post");
        const auto empty=finite.advance();
        if(empty.network.state!=NetworkLoopState::notification_invalid||
           empty.network.turn||empty.network.wake||empty.stop||empty.display||
           witness.polls!=polls_before_empty||witness.stops!=1||witness.closes!=1)
            fail("SDK empty notification retirement");
        if(!post(owner_work_bit)||finite.advance().network.state!=NetworkLoopState::notification_invalid||
           witness.polls!=polls_before_empty||witness.closes!=1)
            fail("SDK empty notification terminal state");
        // The actual SDK adapter must use the due wake after a late
        // display rather than wait indefinitely or return stale data.
        // A STOP posted during that callback still wins the next dispatch.
        struct DashboardDeadlineWitness {
            TaskHandle_t task{};
            std::optional<NetworkTick> deadline{},entered{},finished{};
            unsigned polls{},stops{},displays{},closes{};
            bool post_stop{},posted{};
            CandidateNetworkTurn poll_network_turn() noexcept {
                ++polls;CandidateNetworkTurn turn{};
                turn.wifi=polls==1?WifiConnectionState::admitted:WifiConnectionState::retired;
                if(polls==1)turn.cleanup_deadline=deadline;
                return turn;
            }
            thm::LocalStopStatus local_stop() noexcept {++stops;return thm::LocalStopStatus::delivered_mock;}
            CandidateLocalDisplay local_dashboard() noexcept {
                ++displays;entered=platform_monotonic_tick();
                // This is an isolated Linux test callback, not an SDK
                // provider implementation or an actual device delay.
                // The Linux scheduler can interrupt POSIX usleep. Yield
                // using the real SDK task API, then check the actual clock;
                // bound the attempts even if the host timing is abnormal.
                finished=entered;
                for(unsigned attempt=0;attempt<4&&finished&&deadline&&*finished<*deadline;++attempt){
                    vTaskDelay(pdMS_TO_TICKS(550));
                    finished=platform_monotonic_tick();
                }
                if(post_stop)posted=signal_owner_stop(task);
                CandidateLocalDisplay display{};display.wifi=WifiConnectionState::retired;return display;
            }
            void close() noexcept {++closes;}
        };
        for(bool post_stop:{false,true}){
            DashboardDeadlineWitness late{};late.task=task;late.post_stop=post_stop;
            late.deadline=platform_deadline(platform_monotonic_tick(),500000);
            SdkNetworkOwnerLoop late_loop(late,task,1000000,2000000);
            if(!late.deadline||!post(owner_work_bit|owner_display_bit))fail("SDK dashboard due fixture post");
            const auto scheduled=late_loop.try_advance();
            if(scheduled.network.state!=NetworkLoopState::serviced||!scheduled.network.turn||
               scheduled.network.wake!=late.deadline||scheduled.display||scheduled.stop||late.polls!=1||late.displays)
                fail("SDK dashboard due scheduled");
            const auto result=late_loop.advance();
            if(!late.entered||!late.finished||*late.entered>=*late.deadline||*late.finished<*late.deadline)
                fail("SDK overdue dashboard witness did not cross deadline");
            if(late.displays!=1||late.closes||result.display||result.network.wake)
                fail("SDK overdue dashboard refused");
            if(post_stop){
                if(!late.posted||!result.stop||*result.stop!=thm::LocalStopStatus::delivered_mock||
                   result.network.turn||late.stops!=1||late.polls!=1)
                    fail("SDK overdue dashboard STOP priority");
                const auto cleanup=late_loop.try_advance();
                if(cleanup.network.state!=NetworkLoopState::serviced||!cleanup.network.turn||
                   cleanup.network.turn->wifi!=WifiConnectionState::retired||cleanup.network.wake||
                   cleanup.stop||cleanup.display||late.polls!=2)
                    fail("SDK overdue dashboard separate post-STOP cleanup");
            }else if(result.stop||result.network.state!=NetworkLoopState::serviced||!result.network.turn||
                     result.network.turn->wifi!=WifiConnectionState::retired||late.polls!=2||late.stops)
                fail("SDK overdue dashboard immediate cleanup");
            const auto quiet=late_loop.try_advance();
            if(quiet.network.state!=NetworkLoopState::waiting||quiet.network.turn||quiet.network.wake||
               quiet.stop||quiet.display||late.polls!=2||late.displays!=1||late.closes)
                fail("SDK overdue dashboard no retry");
        }
        std::puts("THERMION_SDK_DASHBOARD_DEADLINE 2/2 PASS");
        std::puts("THERMION_SDK_SELECTED_EMPTY_NOTIFICATION PASS");
        std::puts("THERMION_SDK_SELECTED_OWNER_ADAPTER PASS");
        std::puts("THERMION_SDK_SELECTED_STATIC_WEB_PREVIEW PASS");
        std::puts("THERMION_SDK_SELECTED_NOTIFICATION_INVALID PASS");
        std::puts("THERMION_SDK_SELECTED_OWNER_RETIRED PASS");
        std::puts("THERMION_SDK_SELECTED_INPUT_LOSS PASS");
        std::puts("THERMION_SDK_SELECTED_BOOT PASS");
        std::fflush(stdout);std::exit(0);
}

}
extern "C" void app_main(){
    using P=SdkTlsProgress;
    auto* ca_path=std::getenv("THM_TLS_CA");
    auto* port_text=std::getenv("THM_TLS_PORT");
    auto* mode=std::getenv("THM_TLS_CASE");
    if(mode&&std::strcmp(mode,"product_printer")==0)product_printer_fixture();
    if(mode&&std::strcmp(mode,"product_diagnostics")==0)product_diagnostics_fixture();
    if(mode&&std::strcmp(mode,"product_maintenance")==0)product_maintenance_fixture();
    if(mode&&std::strcmp(mode,"product_wifi")==0)product_wifi_fixture();
    if(mode&&std::strcmp(mode,"product_preferences")==0)product_preferences_fixture();
    if(mode&&std::strcmp(mode,"product_api")==0)product_api_case();
    if(mode&&std::strncmp(mode,"product_ui_",11)==0)product_ui_case(mode);
    if(mode&&(std::strcmp(mode,"async_startup_denied")==0||std::strcmp(mode,"async_startup_revoke")==0)){
        const auto checks=sdk_async_preview_startup_checks(std::strcmp(mode,"async_startup_revoke")==0);
        std::printf("THERMION_SDK_ASYNC_STARTUP_CASE %s %u/7\n",mode,checks);
        std::fflush(stdout);std::exit(checks==7?0:1);
    }
    if(mode&&std::strcmp(mode,"async_wake")==0){
        const auto checks=sdk_async_preview_wake_checks();
        std::printf("THERMION_SDK_ASYNC_WAKE %u/7\n",checks);
        std::fflush(stdout);std::exit(checks==7?0:1);
    }
    if(mode&&std::strcmp(mode,"async_retirement")==0){
        const auto checks=sdk_async_preview_retirement_checks();
        std::printf("THERMION_SDK_ASYNC_RETIREMENT %u/11\n",checks);
        std::fflush(stdout);std::exit(checks==11?0:1);
    }
    if(mode&&std::strcmp(mode,"async_ready")==0){
        const auto checks=sdk_async_preview_ready_checks();
        std::printf("THERMION_SDK_ASYNC_READY %u/33\n",checks);
        std::fflush(stdout);std::exit(checks==33?0:1);
    }
    if(mode&&std::strcmp(mode,"async_terminal_progress")==0){
        const auto checks=sdk_async_preview_terminal_progress_checks();
        std::printf("THERMION_SDK_ASYNC_TERMINAL_PROGRESS %u/9\n",checks);
        std::fflush(stdout);std::exit(checks==9?0:1);
    }
    if(mode&&(std::strcmp(mode,"async_entry")==0||std::strcmp(mode,"async_entry_denied")==0)){
        const bool approved=std::strcmp(mode,"async_entry")==0;
        const auto expected=approved?25u:11u;
        const auto checks=sdk_async_preview_entry_checks(approved);
        std::printf("THERMION_SDK_ASYNC_ENTRY_CASE %s %u/%u\n",mode,checks,expected);
        std::fflush(stdout);std::exit(checks==expected?0:1);
    }
    if(mode&&std::strcmp(mode,"async_preview")==0){
        const auto checks=sdk_async_preview_checks(false);
        std::printf("THERMION_SDK_ASYNC_PREVIEW %u/17\n",checks);
        std::fflush(stdout);std::exit(checks==17?0:1);
    }
    if(mode&&std::strcmp(mode,"async_owner_stop")==0){
        const auto checks=sdk_async_preview_checks(true);
        std::printf("THERMION_SDK_ASYNC_OWNER_STOP %u/8\n",checks);
        std::fflush(stdout);std::exit(checks==8?0:1);
    }
    if(mode&&std::strncmp(mode,"worker_launch_",14)==0){
        const auto checks=sdk_web_worker_launch_checks(mode);
        std::printf("THERMION_SDK_WEB_LAUNCH_CASE %s %u/4\n",mode,checks);
        std::fflush(stdout);std::exit(checks==4?0:1);
    }
    if(mode&&std::strcmp(mode,"worker_deadline")==0){
        const auto checks=sdk_web_worker_task_checks(false);
        std::printf("THERMION_SDK_WEB_DEADLINE %u/14\n",checks);
        std::fflush(stdout);std::exit(checks==14?0:1);
    }
    if(mode&&std::strcmp(mode,"worker_task")==0){
        const auto checks=sdk_web_worker_task_checks();
        std::printf("THERMION_SDK_WEB_TASK %u/14\n",checks);
        std::fflush(stdout);std::exit(checks==14?0:1);
    }
    // Separate real IPv4 loopback fixture; no request listener on external addresses.
    if(mode&&std::strcmp(mode,"preview_loopback")==0){preview_loopback_case();return;}
    // No CA, socket, NVS or radio initialization for this profile test.
    if(mode&&std::strcmp(mode,"selected_boot")==0){selected_boot_case();return;}
    if(!ca_path||!port_text||!mode)fail("missing fixture");
    char* end{};
    const auto port=std::strtoul(port_text,&end,10);
    if(!port||port>65535||!end||*end)fail("port");
    std::array<unsigned char,4096> ca{};
    auto* file=std::fopen(ca_path,"rb");
    if(!file)fail("CA file");
    const auto size=std::fread(ca.data(),1,ca.size(),file);
    const bool valid=size&&std::feof(file)&&!std::ferror(file);
    std::fclose(file);
    if(!valid)fail("CA size");
    Witness w;
    NetworkStatusPort network{&w,[](void* context,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
        if(!now||!static_cast<Witness*>(context)->network)return {};
        return NetworkStatus{LinkPhase::addressed,identity,*now,*now};
    }};
    TlsWallTimePort wall{&w,[](void* context) noexcept -> std::optional<std::time_t>{
        if(!static_cast<Witness*>(context)->time)return {};
        return std::time(nullptr);
    }};
    const bool moon=std::strcmp(mode,"moon")==0;
    const bool revoked=std::strcmp(mode,"revoked")==0;
    const bool query=std::strcmp(mode,"query")==0||moon;
    const bool abrupt=std::strcmp(mode,"abrupt")==0;
    const bool trailing=std::strcmp(mode,"trailing")==0;
    const bool good=std::strcmp(mode,"valid")==0;
    const bool transport=good||query||abrupt||trailing||revoked;
    const bool wrong_name=std::strcmp(mode,"name")==0;
    std::uint32_t required=0;
    if(wrong_name)required=MBEDTLS_X509_BADCERT_CN_MISMATCH;
    else if(std::strcmp(mode,"ca")==0)required=MBEDTLS_X509_BADCERT_NOT_TRUSTED;
    else if(std::strcmp(mode,"expired")==0)required=MBEDTLS_X509_BADCERT_EXPIRED;
    else if(!transport)fail("unknown case");
    if(good){
        w.time=false;
        SdkLocalTls unavailable(network,wall);
        if(unavailable.begin(static_cast<std::uint16_t>(port),"thermion.test",{ca.data(),size},identity,1000000,true)||
           unavailable.step()!=P::refused)fail("missing wall time");
        w.time=true;
    }
    constexpr SessionToken token{TransportLane::http,identity,1,1};
    const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000);
    if(!deadline)fail("clock");
    const auto selected=moon||trailing||revoked?ReadOnlyQuery::moonraker_status:ReadOnlyQuery::prusalink_status;
    if(query){
        using Q=PrinterHttpProgress;
        const pa::AdvisoryConfig cfg{{moon?pa::PrinterProvider::klipper:pa::PrinterProvider::prusa,11,22},
                                     true,true,false,1000000,0,0};
        const auto p=static_cast<std::uint16_t>(port);
        constexpr NetworkIdentity admitted{2,1};
        constexpr SessionToken root_token{TransportLane::http,admitted,1,1};
        // Moonraker uses an explicitly admitted non-loopback private address
        // on the isolated CI container; PrusaLink keeps the prior loopback.
        LanTlsEndpoint endpoint{};
        std::array<unsigned char,32> digest{};
        LanTlsTrustOwner cancel_trust;
        TestPrinterAnchor anchor;
        PrinterTrustProfile profile{};
        NvsPrinterTrustAuthority trust(17,anchor.port());
        if(moon){
            const auto* ip=std::getenv("THM_TLS_LAN_IP");
            in_addr numeric{};
            if(!ip||inet_pton(AF_INET,ip,&numeric)!=1)fail("LAN fixture address");
            const auto addr=ntohl(numeric.s_addr);
            endpoint={addr,addr,p,{"eth0"}};
            if(!valid_lan_endpoint(endpoint)||crypto_hash_sha256(digest.data(),ca.data(),size)!=0)fail("LAN fixture trust");
            const auto check_start=platform_monotonic_tick(),check_end=platform_deadline(check_start,1000000);
            const auto expires=platform_deadline(check_start,5000000);
            if(!check_end||!expires)fail("LAN fixture time");
            if(!cancel_trust.provision(endpoint,root_token,selected,"thermion.test",digest,*check_start,*expires,true))
                fail("LAN explicit provisioning");
            auto local_token=root_token;local_token.network=identity;
            auto wrong=endpoint;wrong.port=static_cast<std::uint16_t>(p==65535?p-1:p+1);
            {
                LanTlsTrustOwner lower;
                if(!lower.provision(endpoint,local_token,selected,"thermion.test",digest,*check_start,*expires,true))
                    fail("wrong endpoint fixture");
                SdkLocalTls denied(network,wall);
                if(denied.begin_lan_status_until(wrong,"thermion.test",{ca.data(),size},lower.port(),selected,
                     local_token,*check_start,*check_end,true))fail("foreign endpoint");
            }
            {
                LanTlsTrustOwner lower;auto foreign=digest;foreign[0]^=1;
                if(!lower.provision(endpoint,local_token,selected,"thermion.test",foreign,*check_start,*expires,true))
                    fail("wrong CA fixture");
                SdkLocalTls denied(network,wall);
                if(denied.begin_lan_status_until(endpoint,"thermion.test",{ca.data(),size},lower.port(),selected,
                     local_token,*check_start,*check_end,true))fail("foreign CA");
            }
            {
                LanTlsTrustOwner lower;
                if(!lower.provision(endpoint,local_token,selected,"thermion.test",digest,*check_start,*expires,true))
                    fail("LAN revoke fixture");
                SdkLocalTls retired(network,wall);
                if(!retired.begin_lan_status_until(endpoint,"thermion.test",{ca.data(),size},lower.port(),selected,
                      local_token,*check_start,*check_end,true))fail("LAN revoke begin");
                lower.revoke();
                if(retired.step_status()!=SdkTlsQueryProgress::refused||!lower.retired())fail("LAN revoke before connect");
            }
            // Missing or foreign interface must be refused before opening
            // a socket. An explicitly admitted nonexistent interface must
            // fail inside actual SDK socket setup, never fall back to eth0.
            {
                auto invalid=endpoint;invalid.interface={};
                LanTlsTrustOwner lower;
                if(lower.provision(invalid,local_token,selected,"thermion.test",digest,*check_start,*expires,true))
                    fail("missing interface admitted");
                if(!lower.provision(endpoint,local_token,selected,"thermion.test",digest,*check_start,*expires,true))
                    fail("interface scope fixture");
                auto foreign=endpoint;foreign.interface={"zz99"};
                SdkLocalTls denied(network,wall);
                if(denied.begin_lan_status_until(foreign,"thermion.test",{ca.data(),size},lower.port(),selected,
                   local_token,*check_start,*check_end,true))fail("foreign interface admitted");
            }
            {
                auto missing=endpoint;missing.interface={"zz99"};
                LanTlsTrustOwner lower;
                const auto begin=platform_monotonic_tick(),until=platform_deadline(begin,1000000);
                if(!until||!lower.provision(missing,local_token,selected,"thermion.test",digest,*begin,*until,true))
                    fail("SDK bind failure fixture");
                SdkLocalTls denied(network,wall);
                if(!denied.begin_lan_status_until(missing,"thermion.test",{ca.data(),size},lower.port(),selected,
                     local_token,*begin,*until,true)||denied.step_status()!=SdkTlsQueryProgress::refused||
                   !lower.retired())fail("SDK interface fallback");
                std::printf("THERMION_TLS_INTERFACE_BIND_REFUSAL PASS\n");
            }
            // Exact claim, no duplicate claimant, no extended deadline, no
            // reuse after release. No socket needed for authority-only checks.
            {
                LanTlsTrustOwner lease;
                if(!lease.provision(endpoint,local_token,selected,"thermion.test",digest,*check_start,*expires,true))
                    fail("lease fixture");
                const auto port=lease.port();
                const LanTlsAdmission request{endpoint,local_token,selected,"thermion.test",digest,*check_end};
                auto changed=request;changed.deadline=*expires;
                if(!port.claim(port.context,request,*check_start)||port.claim(port.context,request,*check_start)||
                   !port.check(port.context,request,*check_start)||port.check(port.context,changed,*check_start))
                    fail("lease binding");
                port.finish(port.context,request,true);
                if(!lease.retired()||port.claim(port.context,request,*check_start))fail("lease replay");
            }
        }
        if(moon){
            profile={17,1,{2,20},endpoint,selected,{"thermion.test"},digest,true};
            provision_nvs(anchor,profile);
        }
        auto begin_root=[&](CandidateApplication& app,bool approval,std::string_view name="thermion.test"){
            if(moon)return app.begin_lan_printer_tls(endpoint,name,{ca.data(),size},
                                                    wall,root_token,1000000,approval);
            return app.begin_local_printer_tls(p,name,{ca.data(),size},wall,root_token,1000000,approval);
        };
        {
            RootNetwork f;auto ports=f.ports();if(moon)ports.printer_tls_trust=cancel_trust.port();
            static std::optional<CandidateApplication> cancellation_storage;
            auto& canceled=cancellation_storage.emplace(thm::MockSafetyConfig{{11,22,{1,2,3},10,2},7,100,200},
                thm::NumericMockConfig{2,1,100,5},10000000,1,CandidateLocalStorage{},ImageTrustPolicy{},ports);
            if(canceled.begin_wifi_setup(1,1,20,5000000,true)!=WifiSetupResult::testing||
               canceled.confirm_wifi_setup(1,true)!=WifiSetupResult::committed||
               !canceled.select_printer(ports.network,cfg))
                fail("root STOP fixture");
            // Refuse invalid names before touching the provider session.
            // While the borrowed network is unavailable, malformed local
            // input must not observe its loss or retire root admission.
            if(begin_root(canceled,true,"thermion/test"))fail("invalid TLS name admitted");
            f.available=false;
            if(begin_root(canceled,true,".thermion.test"))fail("invalid TLS name with unavailable network");
            f.available=true;
            if(canceled.wifi_connection_state()!=WifiConnectionState::admitted||
               (moon&&cancel_trust.retired())||!begin_root(canceled,true))
                fail("invalid TLS name consumed provider or network authority");
            std::printf("THERMION_TLS_ROOT_NAME_PREFLIGHT PASS\n");
            if(canceled.local_stop()!=thm::LocalStopStatus::delivered_mock||
               canceled.step_printer_http()!=Q::refused||canceled.printer_view().network||
               begin_root(canceled,true))
                fail("root STOP retirement");
            if(moon&&!cancel_trust.retired())fail("STOP grant not retired");
            cancellation_storage.reset();
        }
        if(moon)for(bool lost:{false,true}){
            RootNetwork canceled_network;auto canceled_ports=canceled_network.ports();
            NvsPrinterTrustAuthority canceled_authority(17,anchor.port());
            canceled_ports.printer_tls_trust=canceled_authority.port();
            static std::optional<CandidateApplication> periodic_cancellation_storage;
            auto& canceled=periodic_cancellation_storage.emplace(thm::MockSafetyConfig{{11,22,{1,2,3},10,2},7,100,200},
                thm::NumericMockConfig{2,1,100,5},10000000,1,CandidateLocalStorage{},ImageTrustPolicy{},canceled_ports);
            if(canceled.begin_wifi_setup(1,1,20,5000000,true)!=WifiSetupResult::testing||
               canceled.confirm_wifi_setup(1,true)!=WifiSetupResult::committed||
               !canceled.select_printer(canceled_ports.network,cfg)||
               !canceled.start_periodic_printer(canceled_authority,endpoint,"thermion.test",{ca.data(),size},
                                               wall,root_token,750000,5000000,2,true)||
               !canceled.next_printer_poll_tick())
                fail("periodic cancellation fixture");
            if(lost){
                const auto gate=canceled.wifi_network_port();
                if(!gate.context)fail("periodic loss gate");
                canceled_network.available=false;
                // Borrowed callback alone marks loss; no root dashboard or
                // service poll may perform cleanup before the due-tick check.
                if(gate.current(platform_monotonic_tick())||canceled.next_printer_poll_tick())
                    fail("retired schedule still advertised");
                canceled_network.available=true;
                if(canceled.poll_periodic_printer()!=PeriodicPrinterProgress::refused||
                   canceled.wifi_setup_state()!=WifiSetupResult::committed||
                   gate.current(platform_monotonic_tick()))
                    fail("waiting schedule revived after loss");
                std::printf("THERMION_TLS_WAITING_GATE_LOSS PASS\n");
            }else if(canceled.local_stop()!=thm::LocalStopStatus::delivered_mock)
                fail("periodic STOP before socket");
            if(canceled.next_printer_poll_tick()||
               canceled.poll_periodic_printer()!=PeriodicPrinterProgress::refused||
               canceled.printer_view().network)
                fail("periodic cancellation retirement");
            periodic_cancellation_storage.reset();
        }
        {
        RootNetwork f;auto ports=f.ports();RootPreferences prefs;
        if(moon)ports.printer_tls_trust=trust.port();
        static std::optional<CandidateApplication> app_storage;
        auto& app=app_storage.emplace(thm::MockSafetyConfig{{11,22,{1,2,3},10,2},7,100,200},
            thm::NumericMockConfig{2,1,100,5},10000000,1,prefs.ports(),ImageTrustPolicy{},ports);
        struct ResetRoot {
            std::optional<CandidateApplication>& storage;
            ~ResetRoot(){storage.reset();}
        } reset_root{app_storage};
        if(app.select_printer(ports.network,cfg)||
           app.begin_wifi_setup(1,1,20,5000000,true)!=WifiSetupResult::testing||
           app.select_printer(ports.network,cfg)||
           app.confirm_wifi_setup(1,true)!=WifiSetupResult::committed||
           !app.select_printer(ports.network,cfg))
            fail("root admitted network");
        using R=PeriodicPrinterProgress;
        if(moon){
            if(app.start_periodic_printer(trust,endpoint,"thermion.test",{ca.data(),size},wall,root_token,
                                         750000,5000000,2,false)||
               !app.start_periodic_printer(trust,endpoint,"thermion.test",{ca.data(),size},wall,root_token,
                                           750000,5000000,2,true)||
               !app.next_printer_poll_tick()||app.poll_periodic_printer()!=R::pending||
               app.next_printer_poll_tick()||app.step_printer_http()!=Q::refused)
                fail("periodic root admission");
        }else if(begin_root(app,false)||!begin_root(app,true))fail("root admitted TLS begin");
        NetworkOwnerLoop owner_loop(app,1000,5000);
        bool work_signaled=true;
        auto wait_for_wake=[&](std::optional<NetworkTick> wake) noexcept {
            if(!wake)fail("live network loop missing wake");
            const auto now=platform_monotonic_tick();
            if(!now)fail("network loop clock");
            if(*wake>*now){
                const auto delay=*wake-*now;
                timespec duration{static_cast<time_t>(delay/1000000),
                                  static_cast<long>((delay%1000000)*1000)};
                (void)nanosleep(&duration,nullptr);
            }
        };
        auto step_root=[&]() noexcept {
            const auto event=owner_loop.dispatch_notifications(work_signaled?owner_work_bit:0U);
            if(event.stop)fail("unexpected local STOP notification");
            const auto& dispatched=event.network;
            work_signaled=false;
            if(dispatched.state==NetworkLoopState::waiting){
                wait_for_wake(dispatched.wake);
                return Q::pending;
            }
            if(dispatched.state!=NetworkLoopState::serviced||!dispatched.turn)
                fail("network owner loop dispatch");
            const auto& turn=*dispatched.turn;
            if(turn.wifi!=WifiConnectionState::admitted||turn.signed_exchange||turn.service_running)
                fail("network owner turn admission");
            const auto now=platform_monotonic_tick();
            if(!now||!turn.next_wake(now,1000,5000))fail("network turn wake hint");
            if(turn.printer_http==Q::pending
#ifdef ESP_PLATFORM
               ||turn.periodic==R::pending
#endif
            ){
                if(!turn.cleanup_deadline||
                   turn.next_wake(now,1000,5000)!=std::max(*now,std::min(*now+1000,*turn.cleanup_deadline))||
                   turn.next_wake(*turn.cleanup_deadline-1,1000,5000)!=turn.cleanup_deadline)
                    fail("active transport cleanup deadline");
            }
            if(moon&&turn.printer_http)fail("mixed printer lanes");
            const auto periodic=turn.periodic.value_or(R::refused);
            const auto progress=!moon?turn.printer_http.value_or(Q::refused):
                (periodic==R::delivered?Q::delivered:
                (periodic==R::pending||periodic==R::waiting)?Q::pending:Q::refused);
            if(progress==Q::pending)wait_for_wake(dispatched.wake);
            return progress;
        };
        const auto initial=app.local_dashboard();
        if(!initial.enabled||initial.wifi!=WifiConnectionState::admitted||
           initial.printer.activity||initial.printer.progress_permille||
           app.begin_local_printer_http(p,root_token,1000000,true)||
           begin_root(app,true)||
           app.submit_printer(root_token,std::span<const std::uint8_t>{},1000000))
            fail("root pending operation isolation");
        auto progress=Q::pending;
        for(unsigned i=0;i<2000&&progress==Q::pending;++i){
            progress=step_root();
        }
        // The same serialized owner handles presentation on a waiting
        // turn, without returning a network claim alongside a later read.
        auto read_owner_display=[&]() noexcept -> CandidateLocalDisplay {
            for(unsigned attempt=0;attempt<16;++attempt){
                const auto event=owner_loop.dispatch_notifications(attempt==0?owner_display_bit:0U);
                if(event.stop)fail("unexpected STOP in presentation");
                if(event.display){
                    if(event.network.turn||event.network.state!=NetworkLoopState::waiting)
                        fail("mixed network and presentation result");
                    return *event.display;
                }
                if(event.network.state!=NetworkLoopState::serviced||!event.network.turn||
                   event.network.turn->signed_exchange||
                   event.network.turn->printer_http==Q::delivered||
                   event.network.turn->periodic==R::delivered)
                    fail("presentation owner turn");
            }
            fail("presentation unavailable after bounded owner turns");
        };
        const auto view=app.printer_view();
        const auto display=read_owner_display();
        if(progress!=Q::delivered||view.network!=admitted||!view.observation.activity||
           view.observation.activity->value!=pa::PrinterActivity::printing||
           !view.observation.progress_permille||view.observation.progress_permille->value!=500||
           view.observation.chamber_milli_c||view.revisions.activity!=1||view.revisions.progress!=1||
           !display.enabled||display.wifi!=WifiConnectionState::admitted||
           display.printer.provider!=cfg.source.provider||
           display.printer.activity!=pa::PrinterActivity::printing||display.printer.progress_permille!=500||
           display.history.heater_applied()||display.history.fan_rotation()||
           app.thermal().heater.applied()||app.thermal().fan.applied()||!app.mode().stop_asserted()||
           prefs.writes||app.step_printer_http()!=Q::refused)
            fail("root advisory delivery");
        if(moon){
            const auto displayed=synthetic_moonraker_presentation(view,cfg,root_token,platform_monotonic_tick());
            if(displayed.state!=AdvisoryDisplayState::current||displayed.fixture_identity!=cfg.source||
               displayed.activity.value!=pa::PrinterActivity::printing||displayed.progress_permille.value!=500||
               !displayed.activity.age_us||!displayed.progress_permille.age_us||
               displayed.chamber!=AdvisoryDisplayState::unsupported)fail("read-only synthetic advisory presentation");
            std::printf("THERMION_SYNTHETIC_PRINTER_ADVISORY scope=fixture_only provider=moonraker fixture_model_id=11 fixture_firmware_id=22 activity=printing progress_permille=%u activity_age_us=%llu progress_age_us=%llu chamber=unsupported\n",
                static_cast<unsigned>(*displayed.progress_permille.value),
                static_cast<unsigned long long>(*displayed.activity.age_us),
                static_cast<unsigned long long>(*displayed.progress_permille.age_us));
            const auto due=app.next_printer_poll_tick();
            const auto now=platform_monotonic_tick();
            const auto turn=app.poll_network_turn();
            if(!due||!now||*due<=*now||turn.wifi!=WifiConnectionState::admitted||
               turn.periodic!=R::waiting||turn.next_periodic_tick!=due||
               app.next_printer_poll_tick()!=due||
               turn.next_wake(*now,1000,5000)!=std::min(*due,*now+5000)||
               turn.next_wake(*now,1000,1000000)!=*due||
               turn.next_wake(*due+1,1000,5000)!=*due+1||!turn.cleanup_deadline||
               *turn.cleanup_deadline<=*due)fail("periodic early poll or wake hint");
            std::printf("THERMION_TLS_NETWORK_WAKE_HINT PASS\n");
            // The same owner loop now drives waiting and active phases.
            // Only this Linux qualification harness sleeps; the adapter
            // returns an absolute wake for a platform notification wait.
            progress=Q::pending;
            for(unsigned i=0;i<2000&&progress==Q::pending;++i){
                progress=step_root();
            }
            const auto updated=app.printer_view();
            const auto next_display=read_owner_display();
            if(progress!=Q::delivered||updated.network!=admitted||
               !updated.observation.progress_permille||updated.observation.progress_permille->value!=750||
               updated.revisions.activity!=2||updated.revisions.progress!=2||
               next_display.printer.progress_permille!=750||prefs.writes||
               app.step_printer_http()!=Q::refused||app.next_printer_poll_tick()||
               app.poll_periodic_printer()!=R::complete)
                fail("root second advisory");
            auto replacement=root_token;++replacement.session;
            if(app.start_periodic_printer(trust,endpoint,"thermion.test",{ca.data(),size},wall,root_token,
                                          750000,5000000,1,true)||
               app.start_periodic_printer(trust,endpoint,"thermion.test",{ca.data(),size},wall,replacement,
                                          750000,5000000,1,false)||
               !app.start_periodic_printer(trust,endpoint,"thermion.test",{ca.data(),size},wall,replacement,
                                           750000,5000000,1,true)||
               app.local_dashboard().printer.progress_permille)
                fail("approved replacement session");
            work_signaled=true;
            progress=Q::pending;
            for(unsigned i=0;i<2000&&progress==Q::pending;++i){
                progress=step_root();
            }
            const auto restarted=app.printer_view();
            if(progress!=Q::delivered||!restarted.observation.progress_permille||
               restarted.observation.progress_permille->value!=900||
               restarted.revisions.progress!=1||app.poll_periodic_printer()!=R::complete)
                fail("replacement advisory");
            std::printf("THERMION_TLS_APPROVED_SESSION_RESTART PASS\n");
            std::printf("THERMION_TLS_PERIODIC_STATUS PASS\n");
            std::printf("THERMION_TLS_REPEATED_STATUS PASS\n");
        }
        std::printf("THERMION_TLS_NETWORK_SCHEDULED_LOOP PASS\n");
        std::printf("THERMION_TLS_NETWORK_CLEANUP_DEADLINE PASS\n");
        std::printf("THERMION_TLS_NETWORK_OWNER_TURN PASS\n");
        const auto old_gate=app.wifi_network_port();
        if(!old_gate.context||app.prepare_network_recovery(true)||
           app.wifi_connection_state()!=WifiConnectionState::admitted)
            fail("healthy recovery refused");
        f.available=false;
        if(moon){
            // Completed run still owns replacement eligibility until the
            // gate loses its admitted identity. A direct borrowed-port
            // observation must invalidate it before any display poll.
            if(old_gate.current(platform_monotonic_tick())||
               app.poll_periodic_printer()!=R::refused)
                fail("completed schedule survived borrowed gate loss");
            std::printf("THERMION_TLS_COMPLETED_GATE_LOSS PASS\n");
        }
        const auto lost=read_owner_display();
        if(lost.wifi!=WifiConnectionState::retired||lost.printer.provider||lost.printer.activity||
           lost.printer.progress_permille||app.printer_view().network||
           app.wifi_setup_state()!=WifiSetupResult::committed)fail("root lost network");
        if(moon){
            const auto absent=synthetic_moonraker_presentation(app.printer_view(),cfg,root_token,platform_monotonic_tick());
            if(absent.state!=AdvisoryDisplayState::unavailable||absent.fixture_identity||
               absent.activity.value||absent.progress_permille.value)fail("lost advisory still displayed");
            std::puts("THERMION_SYNTHETIC_PRINTER_ADVISORY_LOSS identity=unavailable activity=unavailable progress=unavailable PASS");
        }
        f.available=true;
        if(read_owner_display().wifi!=WifiConnectionState::retired||app.wifi_network_port().context)
            fail("root sticky retirement");
        std::printf("THERMION_TLS_OWNER_PRESENTATION PASS\n");
        if(moon){
            auto newer=root_token;newer.session+=2;
            if(app.start_periodic_printer(trust,endpoint,"thermion.test",{ca.data(),size},wall,newer,
                                          750000,5000000,1,true))fail("restart after network loss");
        }
        if(app.prepare_network_recovery(false)||app.wifi_connection_state()!=WifiConnectionState::retired||
           !app.prepare_network_recovery(true)||app.prepare_network_recovery(true)||
           app.wifi_connection_state()!=WifiConnectionState::closed||
           old_gate.current(platform_monotonic_tick())||app.wifi_network_port().context||
           app.local_dashboard().enabled||app.step_printer_http()!=Q::refused)
            fail("root approved recovery retirement");
        std::printf("THERMION_TLS_RECOVERY_ROOT_RETIRED PASS\n");
        } // retire fixture root before the separate completion-conflict cases
        if(moon){
            // A delivered grant cannot be claimed again even while its
            // durable profile remains enabled. The exact next operation alone may renew.
            const auto n=platform_monotonic_tick(),d=platform_deadline(n,1000000);
            if(!d)fail("delivered grant clock");
            auto grant=trust.port();
            const LanTlsAdmission request{endpoint,root_token,selected,"thermion.test",digest,*d};
            if(grant.claim(grant.context,request,*n))fail("delivered grant replay");
            completion_conflict_cases(anchor.port(),endpoint,{ca.data(),size},wall,root_token,cfg);
            disable_nvs(anchor,profile);
            if(nvs_flash_deinit_partition("thm_local")!=ESP_OK)fail("SDK NVS cleanup");
            std::printf("THERMION_TLS_NVS_ROOT_ADVISORY PASS\n");
            std::printf("THERMION_TLS_INTERFACE_BOUND PASS\n");
            std::printf("THERMION_TLS_PRIVATE_IPV4 PASS\n");
        }
        std::printf("THERMION_TLS_ADVISORY %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_PRINTER_OWNER %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_APPLICATION_ROOT %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_RUNTIME_CASE %s flags=0 PASS\n",mode);
        std::fflush(stdout);
        std::exit(0);
    }
    if(revoked){
        const auto* ip=std::getenv("THM_TLS_LAN_IP");in_addr numeric{};
        if(!ip||inet_pton(AF_INET,ip,&numeric)!=1)fail("revocation address");
        const auto addr=ntohl(numeric.s_addr);
        const LanTlsEndpoint endpoint{addr,addr,static_cast<std::uint16_t>(port),{"eth0"}};
        std::array<unsigned char,32> digest{};
        if(crypto_hash_sha256(digest.data(),ca.data(),size)!=0)fail("revocation digest");
        const PrinterTrustProfile profile{17,1,{2,20},endpoint,selected,{"thermion.test"},digest,true};
        TestPrinterAnchor anchor;
        provision_nvs(anchor,profile);
        NvsPrinterTrustAuthority trust(17,anchor.port());
        if(!trust.issue(token,5000000,true))fail("durable revocation provisioning");
        const auto begin=platform_monotonic_tick(),until=platform_deadline(begin,1000000);
        SdkLocalTls tls(network,wall);
        if(!until||!tls.begin_lan_status_until(endpoint,"thermion.test",{ca.data(),size},trust.port(),selected,
                                      token,*begin,*until,true))fail("revocation begin");
        using Q=SdkTlsQueryProgress;
        auto progress=Q::pending;
        for(unsigned i=0;i<2000&&progress==Q::pending;++i){
            progress=tls.step_status();
            if(progress==Q::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
        }
        if(progress!=Q::delivered)fail("revocation response");
        disable_nvs(anchor,profile);
        SessionPayload output{};output.size=1;output.bytes[0]=0xa5;
        if(tls.take_query_into(output)||output.size!=1||output.bytes[0]!=0xa5||
           tls.step_status()!=Q::refused)fail("revoked response delivered");
        if(nvs_flash_deinit_partition("thm_local")!=ESP_OK)fail("SDK NVS cleanup");
        std::printf("THERMION_TLS_NVS_POST_RESPONSE_REVOKE PASS\n");
        std::printf("THERMION_TLS_POST_HANDSHAKE_REVOKE PASS\n");
        std::printf("THERMION_TLS_RUNTIME_CASE revoked flags=0 PASS\n");
        std::fflush(stdout);std::exit(0);
    }
    SdkLocalTls tls(network,wall);
    const bool combined=abrupt||trailing;
    if(combined){
        if(!tls.begin_status_until(static_cast<std::uint16_t>(port),"thermion.test",{ca.data(),size},
                                   selected,token,*start,*deadline,true))fail("combined begin");
    }else if(!tls.begin(static_cast<std::uint16_t>(port),wrong_name?"wrong.test":"thermion.test",
                  {ca.data(),size},identity,1000000,true))fail("begin");
    if(tls.begin_query(ReadOnlyQuery::prusalink_status,token)||tls.take_query())fail("unverified query");
    auto result=P::pending;
    // Owner deadline is authoritative; the outer bound only prevents a
    // broken test harness spinning forever if the owner fails to retire.
    for(unsigned i=0;!combined&&i<2000&&result==P::pending;++i){
        result=tls.step();
        if(result==P::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
    }
    const auto flags=tls.certificate_failure_flags();
    if(transport){
        using Q=SdkTlsQueryProgress;
        if(good){
            if(result!=P::verified||flags)fail("valid handshake");
            auto wrong=token;wrong.network={2,1};
            if(tls.begin_query(selected,wrong)||tls.begin_query(static_cast<ReadOnlyQuery>(255),token)||
               !tls.begin_query(selected,token)||tls.begin_query(selected,token)||tls.take_query())fail("query admission");
            w.network=false;
            if(tls.step_query()!=Q::refused)fail("network loss before data");
        }else{
            auto progress=Q::pending;
            for(unsigned i=0;i<2000&&progress==Q::pending;++i){
                progress=tls.step_status();
                if(progress==Q::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
            }
            SessionPayload response{};
            response.size=1;response.bytes[0]=0xa5;
            const bool taken=tls.take_query_into(response);
            if(progress!=Q::refused||taken||response.size!=1||response.bytes[0]!=0xa5)
                fail("invalid TLS response delivered or output modified");
            if(tls.take_query_into(response))fail("repeated direct take");
        }
    }else if(result!=P::refused||(flags&required)!=required){
        std::fprintf(stderr,"THERMION_TLS_CERT_EVIDENCE case=%s result=%u flags=%lu required=%lu\n",
                     mode,static_cast<unsigned>(result),static_cast<unsigned long>(flags),
                     static_cast<unsigned long>(required));
        fail("wrong certificate failure reason");
    }
    if(tls.step()!=P::refused||tls.step_query()!=SdkTlsQueryProgress::refused||tls.take_query()||
       tls.begin_query(ReadOnlyQuery::prusalink_status,token)||
       tls.begin(static_cast<std::uint16_t>(port),"thermion.test",{ca.data(),size},identity,1000000,true))
        fail("terminal retirement");
    tls.close();
    std::printf("THERMION_TLS_RUNTIME_CASE %s flags=%lu PASS\n",mode,static_cast<unsigned long>(flags));
    std::fflush(stdout);
    std::exit(0);
}
