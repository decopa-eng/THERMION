#include "candidate_application.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include "platform_clock.hpp"
#include "station_trial_driver.hpp"
#include "sealed_wifi_credentials.hpp"
#ifdef ESP_PLATFORM
#include "nvs_printer_trust.hpp"
#endif
#include <sodium.h>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
struct WipeSeeds{AuthKey& a;AuthKey& b;~WipeSeeds(){sodium_memzero(a.data(),a.size());sodium_memzero(b.data(),b.size());}};
}
CandidateApplication::CandidateApplication(thm::MockSafetyConfig const& config,
    thm::NumericMockConfig const& numeric,NetworkTick status_age,std::uint64_t diagnostic_session,
    CandidateLocalStorage const& storage,ImageTrustPolicy const& image_policy,
    CandidateWifiSetup const& wifi,OtaTargetInspectionPort const& ota_target) noexcept:
    sensor_(config.sensor),safety_(config),modes_(config.generation),
    status_(modes_,status_age),config_(config.generation),epoch_(config.sensor.epoch),
    // Both reads are within one serialized synchronous evaluation. The
    // private clock port is used only after a valid platform tick exists.
    gate_({this,[](void const* p) noexcept{
        return *static_cast<CandidateApplication const*>(p)->cycle_tick_;
    }},{this,[](void const* p) noexcept -> std::optional<thm::MockGateContext>{
        auto const& self=*static_cast<CandidateApplication const*>(p);
        if(!self.cycle_tick_)return {};
        return thm::MockGateContext{self.identity(),self.cycle_tick_,self.decision_,thm::MockEvidence::unknown};
    }}),regulation_({numeric,config.sensor,config.generation}),
    heater_({config.generation,config.sensor.epoch}),fan_({config.generation,config.sensor.epoch}),
    diagnostics_({this,[](void const* p) noexcept {
        // The private diagnostic clock is called only while a valid tick is captured.
        return *static_cast<CandidateApplication const*>(p)->diagnostic_tick_;
    }},diagnostic_session),local_ui_(diagnostic_session,{}, {this,[](void* p) noexcept {
        static_cast<CandidateApplication*>(p)->stop_raw();
    }}),preferences_(storage.preferences),faults_(storage.faults,storage.fault_domain),
    image_verifier_(image_policy,{this,[](void* p) noexcept {
        return static_cast<CandidateApplication*>(p)->image_view_;
    }}),ota_target_(ota_target),wifi_setup_(wifi.backend,wifi.approval,wifi.network,wifi.maximum_duration,wifi.maximum_trial_age,wifi.loss),wifi_network_(wifi.network),wifi_credentials_(wifi.local_credentials),
    wifi_stored_credentials_(wifi.stored_credentials),
    wifi_configured_(wifi.backend.context||wifi.backend.read||wifi.backend.stage||wifi.backend.trial||
        wifi.backend.commit||wifi.backend.abort||wifi.approval.context||wifi.approval.check||
        wifi.network.context||wifi.network.read||wifi.maximum_duration||wifi.maximum_trial_age||wifi.local_credentials||!wifi.stored_credentials.empty()||wifi.loss.context||wifi.loss.retired)
#ifdef ESP_PLATFORM
    ,printer_tls_trust_(wifi.printer_tls_trust)
#endif
{}
CandidateApplication::~CandidateApplication(){close();}
thm::MockGateIdentity CandidateApplication::identity() const noexcept {
    const auto generation=modes_.view().generation;
    return {config_,generation,epoch_,generation};
}
void CandidateApplication::observe_safety(std::optional<thm::Tick> now) noexcept {
    cycle_tick_=now;
    // This application deliberately has no physical source or qualified
    // protection evidence. No caller can substitute a ready mode port.
    decision_=safety_.evaluate({now,sensor_.snapshot(now),config_,
        modes_.view().generation,modes_.view().stop_asserted(),
        thm::MockEvidence::unknown,thm::MockEvidence::unknown,thm::MockEvidence::unknown,
        thm::MockEvidence::unknown,thm::MockEvidence::unknown,thm::MockEvidence::unknown});
}
bool CandidateApplication::refresh() noexcept {
    const auto now=platform_monotonic_tick();
    observe_safety(now);
    const bool captured=status_.capture({now,config_,false,!decision_.inhibited()});
    if(!captured||!now||!modes_.view().stop_asserted()||modes_.view().ready){
        stop_raw();return false;
    }
    if(!evaluate_thermal_denial(now)){stop_raw();return false;}
    return true;
}
bool CandidateApplication::evaluate_thermal_denial(std::optional<thm::Tick> now) noexcept {
    // No application input can supply a permit, physical reference or
    // protective cooling assessment. Evaluate the real existing denial
    // chain at this captured tick, with the current local mode identity.
    const auto mode=modes_.view();
    thermal_.gate=gate_.observe();
    thermal_.regulation=regulation_.evaluate({now,config_,mode,sensor_.control_snapshot(now),
        0,false,thermal_.gate});
    const thm::ThermalMockContext context{now,now,identity(),mode,decision_,thermal_.gate,
        thm::MockEvidence::unknown,thm::MockEvidence::unknown};
    thermal_.heater=heater_.evaluate(context);
    thermal_.fan=fan_.evaluate(context,{},now);
    if(!thermal_.gate.inhibited()||thermal_.gate.applied()||
       thermal_.regulation.numeric.bounded_coordinate!=0||thermal_.regulation.numeric.integral!=0||
       thermal_.heater.applied()||thermal_.fan.applied()){
        return false;
    }
    return true;
}
bool CandidateApplication::unconfigured_thermal_denial_observed() const noexcept {
    using namespace thm;
    constexpr auto required=fault_bit(MockFault::config)|fault_bit(MockFault::snapshot)|
        fault_bit(MockFault::deadline)|fault_bit(MockFault::cooling)|fault_bit(MockFault::protection)|
        fault_bit(MockFault::contradiction)|fault_bit(MockFault::restore)|fault_bit(MockFault::maintenance);
    const auto mode=modes_.view();
    return !config_&&epoch_==SensorEpoch{}&&!wifi_configured_&&
        mode.terminal&&mode.stop_asserted()&&!mode.ready&&!mode.expires_at&&
        decision_.stop_asserted&&decision_.inhibited()&&decision_.incident!=0&&
        (decision_.current&required)==required&&
        (decision_.latched&decision_.current)==decision_.current&&
        !(decision_.current&fault_bit(MockFault::clock))&&
        thermal_.gate.reason==MockGateReason::context_invalid&&
        thermal_.gate.inhibited()&&!thermal_.gate.applied()&&
        thermal_.regulation.status==NumericBoundaryStatus::invalid_config&&
        thermal_.regulation.numeric.status==NumericStatus::invalid_config&&
        !thermal_.regulation.numeric.bounded_coordinate&&!thermal_.regulation.numeric.integral&&
        thermal_.heater.disposition==IntentDisposition::invalid_context&&
        !thermal_.heater.observed_intent&&!thermal_.heater.applied()&&
        thermal_.fan.user==IntentDisposition::invalid_context&&
        thermal_.fan.protective==CoolingDisposition::assessment_required&&
        thermal_.fan.observed_need==CoolingNeed::unknown&&
        !thermal_.fan.observed_rotation()&&!thermal_.fan.observed_airflow()&&!thermal_.fan.applied();
}
bool CandidateApplication::observe_unconfigured_thermal() noexcept {
    if(!owner_available()||config_||epoch_!=thm::SensorEpoch{}||wifi_configured_||
       service_.running()||service_.active())return false;
    const auto mode=modes_.view();
    if(!mode.terminal||!mode.stop_asserted()||mode.ready||mode.expires_at)return false;
    Busy busy(busy_);
    // No API status capture: this selected root has a zero status age
    // and no API admission. Never invent a configuration or fresh sample.
    const auto now=platform_monotonic_tick();
    observe_safety(now);
    const bool ok=now&&evaluate_thermal_denial(now)&&unconfigured_thermal_denial_observed();
    cycle_tick_.reset(); // no retained gate clock/lease from boot
    return ok;
}
void CandidateApplication::record_diagnostic(thm::DiagnosticSignal signal) noexcept {
    diagnostic_tick_=platform_monotonic_tick();
    if(diagnostic_tick_)(void)diagnostics_.record(signal);
    diagnostic_tick_.reset();
}
bool CandidateApplication::display_enabled_raw() noexcept {
    // A fresh confirmed preference gates display only, never STOP.
    const auto pref=preferences_.reload();
    return pref.status==thm::ConfigStatus::loaded&&pref.confirmed&&
        pref.confirmed->preferences.display_enabled;
}
thm::LocalDisplay CandidateApplication::display_history_raw() noexcept {
    diagnostic_tick_=platform_monotonic_tick();
    if(!diagnostic_tick_)return {};
    const auto result=thm::MockLocalUi::project(diagnostics_.snapshot());
    diagnostic_tick_.reset();
    return result;
}
thm::LocalDisplay CandidateApplication::local_display() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    if(!display_enabled_raw())return {};
    return display_history_raw();
}
CandidateLocalDisplay CandidateApplication::local_dashboard() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    if(!display_enabled_raw())return {};
    // History remains historical. Wi-Fi state is sampled separately at
    // the current time; missing history cannot masquerade as live data.
    const auto history=display_history_raw();
    auto wifi=wifi_connection_raw();
    CandidatePrinterDisplay printer{};
    if(wifi==WifiConnectionState::admitted||wifi==WifiConnectionState::unconfigured){
        const auto advisory=printer_.view();
        // The second owner observation can itself be the first observer
        // of link loss. Do not return an admitted Wi-Fi snapshot in that case.
        if(wifi_network_retired_){
            retire_network_consumers();
            wifi=WifiConnectionState::retired;
        }
        else if(advisory.network&&advisory.observation.identity){
            printer.provider=advisory.observation.identity->source.provider;
            if(advisory.observation.activity)printer.activity=advisory.observation.activity->value;
            if(advisory.observation.progress_permille)
                printer.progress_permille=advisory.observation.progress_permille->value;
        }
    }
    return {true,history,wifi,printer};
}
thm::ConfigOutcome CandidateApplication::reload_preferences() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);return preferences_.reload();
}
thm::ConfigOutcome CandidateApplication::update_preferences(thm::ConfigUpdate request) noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    if(service_.running()||!request.authorized)return {thm::ConfigStatus::unauthorized};
    const auto prior=preferences_.reload();
    if(prior.status!=thm::ConfigStatus::loaded)return prior;
    const auto result=preferences_.update(request);
    if(result.status==thm::ConfigStatus::uncertain)
        record_diagnostic(thm::DiagnosticSignal::storage_uncertain);
    return result;
}
thm::FaultRestoreView CandidateApplication::restore_fault_history() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    if(service_.running())return {};
    // Historical data does not satisfy the live safety restore input.
    return faults_.restore_for_boot();
}
thm::FaultJournalOutcome CandidateApplication::record_fault_history(bool local_approval) noexcept {
    if(busy_||closed_||!local_approval)return {};
    Busy busy(busy_);
    if(service_.running())return {};
    // Persist only this core's observed synthetic latched reasons, not
    // arbitrary caller bits. No write on STOP, poll, startup or close.
    (void)faults_.reload();
    const auto result=faults_.record(decision_.latched);
    if(result.status==thm::FaultJournalStatus::uncertain)
        record_diagnostic(thm::DiagnosticSignal::storage_uncertain);
    return result;
}
thm::LocalStopStatus CandidateApplication::local_stop() noexcept {
    if(busy_||closed_)return thm::LocalStopStatus::unavailable;
    Busy busy(busy_);return local_ui_.stop();
}
void CandidateApplication::stop_raw() noexcept {
    modes_.stop();
    service_.stop();
#ifdef ESP_PLATFORM
    if(!manual_printer_allowed())retire_printer_schedule();
    else
#endif
    printer_.cancel_http();
    cycle_tick_.reset();
    thermal_={};
    // STOP precedes logging; absent time or diagnostic failure cannot block it.
    record_diagnostic(thm::DiagnosticSignal::stop_observed);
}
bool CandidateApplication::open_existing(std::string_view partition,std::string_view name_space,
    AuthKey root,AuthKey scope,CheckpointAnchorPort anchor) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);
    return service_.open_existing(partition,name_space,root,scope,anchor);
}
std::optional<std::uint64_t> CandidateApplication::generation() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);return service_.generation();
}
bool CandidateApplication::install_package(std::span<std::uint8_t const> package,std::uint64_t expected,bool approval) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);return service_.install_package(package,expected,approval);
}
bool CandidateApplication::revoke(std::uint64_t expected,bool approval) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);return service_.revoke(expected,approval);
}
bool CandidateApplication::start(NetworkStatusPort network,NetworkTick ttl,NetworkTick expiry,
    AuthKey client_seed,AuthKey server_seed,EntropyAuthorityPort entropy) noexcept {
    WipeSeeds wipe{client_seed,server_seed};
    if(busy_||closed_)return false;
    Busy busy(busy_);
    if(retire_if_network_lost()||!network_source_allowed(network)||service_.running()||!refresh())return false;
    const bool started=service_.start(admitted_network(network),status_.port(),modes_,ttl,expiry,client_seed,server_seed,entropy);
    if(retire_if_network_lost()||!started)return false;
    // Record only a successful service start and its already checked denial.
    // Do not flood the bounded ring on every poll.
    network_used_=true;
    record_diagnostic(thm::DiagnosticSignal::startup);
    record_diagnostic(thm::DiagnosticSignal::gate_denied);
    return true;
}
bool CandidateApplication::begin_for(ApiOperation operation,std::uint64_t generation,NetworkTick duration,bool approval) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);
    if(wifi_network_retired_){retire_network_consumers();return false;}
    if(!service_.running()||service_.active()||!approval||!refresh())return false;
    const bool begun=service_.begin_for(operation,generation,duration,approval);
    if(wifi_network_retired_){retire_network_consumers();return false;}
    return begun;
}
ChallengeTcpResult CandidateApplication::step() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    if(wifi_network_retired_){retire_network_consumers();return {};}
    if(!service_.active()||!refresh())return {};
    const auto result=service_.step();
    if(wifi_network_retired_){retire_network_consumers();return {};}
    return result;
}
bool CandidateApplication::poll_idle() noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);
    if(wifi_network_retired_){retire_network_consumers();return false;}
    const bool live=service_.running()&&!service_.active()&&refresh()&&service_.poll_idle();
    if(wifi_network_retired_){retire_network_consumers();return false;}
    return live;
}
bool CandidateApplication::select_printer(NetworkStatusPort network,pa::AdvisoryConfig config,
    std::string_view serial,SnapmakerProfile profile) noexcept {
    if(busy_||closed_||!manual_printer_allowed())return false;
    Busy busy(busy_);
    if(retire_if_network_lost()||!network_source_allowed(network)||!printer_.select(admitted_network(network),config,serial,profile))return false;
    network_used_=true;return true;
}
bool CandidateApplication::begin_printer(NetworkIdentity id,std::uint64_t session,NetworkTick duration) noexcept {
    if(busy_||closed_||!manual_printer_allowed())return false;
    Busy busy(busy_);
    if(retire_if_network_lost())return false;
    const bool result=network_allowed()&&printer_.begin(id,session,duration);
    return !retire_if_network_lost()&&result;
}
bool CandidateApplication::submit_printer(SessionToken token,std::span<std::uint8_t const> frame,NetworkTick duration) noexcept {
    if(busy_||closed_||!manual_printer_allowed())return false;
    Busy busy(busy_);
    if(retire_if_network_lost())return false;
    const bool result=network_allowed()&&printer_.submit(token,frame,duration);
    return !retire_if_network_lost()&&result;
}
bool CandidateApplication::begin_printer_http(OwnedStream&& stream,SessionToken token,NetworkTick duration,
    std::string_view snapmaker_token) noexcept {
    if(busy_||closed_||!manual_printer_allowed())return false;
    Busy busy(busy_);
    if(retire_if_network_lost())return false;
    const bool result=network_allowed()&&printer_.begin_http(static_cast<OwnedStream&&>(stream),token,duration,snapmaker_token);
    return !retire_if_network_lost()&&result;
}
bool CandidateApplication::begin_local_printer_http(std::uint16_t port,SessionToken token,NetworkTick duration,
    bool approval,std::string_view snapmaker_token) noexcept {
    if(busy_||closed_||!manual_printer_allowed()||!approval)return false;
    Busy busy(busy_);
    if(retire_if_network_lost())return false;
    const bool result=network_allowed()&&printer_.begin_http_local(port,token,duration,snapmaker_token);
    return !retire_if_network_lost()&&result;
}
#ifdef ESP_PLATFORM
bool CandidateApplication::begin_local_printer_tls(std::uint16_t port,std::string_view name,
    std::span<unsigned char const> ca,TlsWallTimePort wall,SessionToken token,NetworkTick duration,bool approval) noexcept {
    if(busy_||closed_||!manual_printer_allowed()||!approval)return false;
    Busy busy(busy_);
    if(retire_if_network_lost())return false;
    const bool result=network_allowed()&&printer_.begin_tls_local(port,name,ca,wall,token,duration);
    return !retire_if_network_lost()&&result;
}
bool CandidateApplication::begin_lan_printer_tls(LanTlsEndpoint endpoint,std::string_view name,
    std::span<unsigned char const> ca,TlsWallTimePort wall,SessionToken token,NetworkTick duration,bool approval) noexcept {
    if(busy_||closed_||!manual_printer_allowed()||!approval||wifi_state_!=WifiSetupResult::committed||!printer_tls_trust_.configured())return false;
    Busy busy(busy_);
    if(retire_if_network_lost())return false;
    const bool result=printer_.begin_tls_lan(endpoint,name,ca,wall,printer_tls_trust_,token,duration);
    return !retire_if_network_lost()&&result;
}
void CandidateApplication::retire_printer_schedule(bool complete) noexcept {
    using S=PrinterSchedule::State;
    if(printer_schedule_.state==S::idle||printer_schedule_.state==S::retired)return;
    // Keep the exact previous session, last clock and authority only for
    // an explicitly approved replacement of a normally finished run.
    auto& run=printer_schedule_;
    if(complete&&run.authority&&run.authority->complete_run()){
        const auto token=run.token;const auto last=run.last;
        auto* authority=run.authority;
        run={};run.state=S::complete;run.token=token;run.last=last;run.authority=authority;
        return;
    }
    if(run.authority)run.authority->revoke();
    run={};run.state=S::retired;
    // A normally completed run leaves the last advisory subject to the
    // existing freshness/session limits. STOP and failure clear it.
    printer_.close();
}
bool CandidateApplication::start_periodic_printer(NvsPrinterTrustAuthority& authority,LanTlsEndpoint endpoint,
    std::string_view name,std::span<unsigned char const> ca,TlsWallTimePort wall,SessionToken token,
    NetworkTick interval,NetworkTick duration,unsigned count,bool approval) noexcept {
    using S=PrinterSchedule::State;
    const bool replacement=printer_schedule_.state==S::complete;
    if(busy_||closed_||(!manual_printer_allowed()&&!replacement)||!approval||
       wifi_network_retired_||wifi_state_!=WifiSetupResult::committed||!printer_tls_trust_.configured()||
       !valid_lan_endpoint(endpoint)||!valid_tls_name(name)||ca.empty()||ca.size()>4096||
       !wall.context||!wall.read||token.lane!=TransportLane::http||!token.session||token.operation!=1||
       !token.network.link||!token.network.address||interval<250000||interval>60000000||
       duration<=1000000||duration>300000000||!count||count>64)return false;
    if(replacement&&(printer_schedule_.authority!=&authority||
       token.network!=printer_schedule_.token.network||token.session<=printer_schedule_.token.session))return false;
    const auto port=authority.port();
    if(port.context!=printer_tls_trust_.context||port.check!=printer_tls_trust_.check||
       port.claim!=printer_tls_trust_.claim||port.finish!=printer_tls_trust_.finish)return false;
    Busy busy(busy_);
    // Freeze the name before any provider callback. The CA is borrowed
    // immutable by contract and verified against the durable profile at use.
    std::array<char,64> frozen{};
    for(std::size_t i=0;i<name.size();++i)frozen[i]=name[i];
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,duration);
    if(!deadline||(replacement&&*now<printer_schedule_.last)||
       addressed_identity(confirmed_network(now),now)!=token.network){
        if(!retire_if_network_lost()&&replacement)retire_printer_schedule();
        return false;
    }
    const auto fresh=platform_monotonic_tick();
    if(!platform_within_deadline(fresh,*now,*deadline)||*deadline-*fresh<=1000000){
        if(replacement)retire_printer_schedule();
        return false;
    }
    const bool begun=replacement?printer_.restart_periodic(token.network,token.session,*deadline):
        printer_.begin(token.network,token.session,*deadline-*fresh);
    if(retire_if_network_lost())return false;
    if(!begun){if(replacement)retire_printer_schedule();return false;}
    printer_schedule_={S::waiting,&authority,endpoint,frozen,ca,wall,token,*fresh,*deadline,*fresh,interval,count,replacement};
    const auto final=platform_monotonic_tick();
    if(!platform_within_deadline(final,*fresh,*deadline)){retire_printer_schedule();return false;}
    printer_schedule_.last=*final;
    return true;
}
std::optional<NetworkTick> CandidateApplication::next_printer_poll_tick() const noexcept {
    if(busy_||closed_||wifi_network_retired_||printer_schedule_.state!=PrinterSchedule::State::waiting)return {};
    return printer_schedule_.due;
}
PeriodicPrinterProgress CandidateApplication::poll_periodic_printer() noexcept {
    using S=PrinterSchedule::State;
    using P=PeriodicPrinterProgress;
    if(busy_||closed_)return P::refused;
    Busy busy(busy_);
    auto& run=printer_schedule_;
    // A borrowed network gate can observe sticky loss between owner turns.
    // Even an idle printer poll is a serialized boundary for both consumers.
    if(retire_if_network_lost())return P::refused;
    if(run.state==S::idle||run.state==S::retired)return P::refused;
    auto fail=[&]() noexcept {
        if(!retire_if_network_lost())retire_printer_schedule();
        return P::refused;
    };
    if(run.state==S::complete)return P::complete;
    const auto now=platform_monotonic_tick();
    if(!platform_within_deadline(now,run.last,run.deadline)||wifi_network_retired_||
       wifi_state_!=WifiSetupResult::committed)return fail();
    run.last=*now;
    if(run.state==S::waiting){
        if(*now<run.due)return P::waiting; // no NVS, network or SDK I/O
        if(run.deadline-*now<=1000000){
            retire_printer_schedule(true);
            return run.state==S::complete?P::complete:P::refused;
        }
        if(addressed_identity(confirmed_network(now),now)!=run.token.network)return fail();
        const auto before=platform_monotonic_tick();
        if(!platform_within_deadline(before,run.last,run.deadline))return fail();
        run.last=*before;
        const bool issued=run.token.operation==1?
            (run.replacement?run.authority->restart(run.token,2000000,true):
                             run.authority->issue(run.token,2000000,true)):
            run.authority->renew(run.token,2000000,true);
        const auto fresh=platform_monotonic_tick();
        if(!issued||wifi_network_retired_||!platform_within_deadline(fresh,run.last,run.deadline))return fail();
        run.last=*fresh;
        if(!printer_.begin_tls_lan(run.endpoint,run.name.data(),run.ca,run.wall,printer_tls_trust_,
                                   run.token,1000000,run.deadline))return fail();
        const auto armed=platform_monotonic_tick();
        if(wifi_network_retired_||!platform_within_deadline(armed,run.last,run.deadline))return fail();
        run.last=*armed;run.state=S::pending;
        return P::pending; // no socket step in the same call
    }
    const auto result=printer_.step_http();
    const auto fresh=platform_monotonic_tick();
    if(wifi_network_retired_||!platform_within_deadline(fresh,run.last,run.deadline)||result==PrinterHttpProgress::refused)return fail();
    run.last=*fresh;
    if(result==PrinterHttpProgress::pending)return P::pending;
    // Only a successfully parsed and delivered root observation may
    // advance the operation watermark. Schedule from completion, not
    // historical due time; missed intervals never cause catch-up bursts.
    if(--run.remaining==0||run.token.operation==std::numeric_limits<std::uint64_t>::max()){
        retire_printer_schedule(true);
        return run.state==S::complete?P::delivered:P::refused;
    }
    const auto due=platform_deadline(fresh,run.interval);
    if(!due||*due>=run.deadline||run.deadline-*due<=1000000){
        retire_printer_schedule(true);
        return run.state==S::complete?P::delivered:P::refused;
    }
    ++run.token.operation;run.due=*due;run.state=S::waiting;
    return P::delivered;
}
#endif
PrinterHttpProgress CandidateApplication::step_printer_http() noexcept {
    if(busy_||closed_||!manual_printer_allowed())return PrinterHttpProgress::refused;
    Busy busy(busy_);
    if(retire_if_network_lost())return PrinterHttpProgress::refused;
    const auto result=network_allowed()?printer_.step_http():PrinterHttpProgress::refused;
    return retire_if_network_lost()?PrinterHttpProgress::refused:result;
}
NativeAdvisory CandidateApplication::printer_view() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    const auto result=network_allowed()?printer_.view():NativeAdvisory{};
    if(wifi_network_retired_){retire_network_consumers();return {};}
    return result;
}
bool CandidateApplication::inspect_update(SignedImageView image,bool local_approval) noexcept {
    if(busy_||closed_||!local_approval)return false;
    Busy busy(busy_);
    if(service_.running()||!modes_.view().stop_asserted())return false;
    return inspect_image_raw(image).has_value();
}
CandidateMaintenanceView CandidateApplication::maintenance_preflight(SignedImageView image,bool approval) noexcept {
    if(busy_||closed_||!approval)return {};
    Busy busy(busy_);
    if(service_.running()||!network_allowed()||!modes_.view().stop_asserted()||!refresh())return {};
    const auto verified=inspect_image_raw(image);
    const bool compatible=verified&&ota_target_.compatible(*verified);
    const auto mode=modes_.view();
    // The actual core has no admitted sensor/protection/backend evidence.
    // Never treat STOP, stored history or a valid image as safety clearance.
    return {verified.has_value(),mode.ready&&!mode.terminal,decision_.current==0&&decision_.latched==0,false,compatible};
}
std::optional<VerifiedTransfer> CandidateApplication::inspect_image_raw(SignedImageView image) noexcept {
    // The caller owns the immutable bytes for this synchronous inspection.
    // Never retain the borrowed span or a successful verification result.
    image_view_=image;
    const auto verified=image_verifier_.current(platform_monotonic_tick());
    image_view_.reset();
    return verified;
}
bool CandidateApplication::network_allowed() const noexcept {
    // Configured (even partially configured) setup is not an admitted
    // connection. Only the completely unconfigured fixture path can
    // use an externally supplied passive network port without a trial.
    return wifi_state_==WifiSetupResult::committed||
        (!wifi_configured_&&wifi_state_==WifiSetupResult::refused);
}
std::optional<NetworkStatus> CandidateApplication::confirmed_network(std::optional<NetworkTick> now) noexcept {
    if(wifi_network_retired_||wifi_state_!=WifiSetupResult::committed||closed_)return {};
    const auto expected=wifi_setup_.committed_identity();
    const auto live=wifi_network_.current(now);
    if(!expected||addressed_identity(live,now)!=expected){
        // An observed loss/identity change consumes this admission.
        // Existing session owners receive unavailable and retire their
        // resources; do not bypass their cleanup by changing wifi_state_.
        wifi_network_retired_=true;return {};
    }
    return live;
}
void CandidateApplication::retire_network_consumers() noexcept {
    // Never destroy a consumer from the borrowed confirmed_network callback.
    // At the serialized root boundary both transports have returned.
    // Durable grants/history remain intact; no restart or storage write.
    service_.stop();
#ifdef ESP_PLATFORM
    if(!manual_printer_allowed())retire_printer_schedule();
#endif
    printer_.close();
}
bool CandidateApplication::retire_if_network_lost() noexcept {
    if(!wifi_network_retired_)return false;
    retire_network_consumers();return true;
}
std::optional<NetworkStatus> CandidateApplication::observe_confirmed_network() noexcept {
    const auto live=confirmed_network(platform_monotonic_tick());
    if(retire_if_network_lost())return {};
    return live;
}
bool CandidateApplication::network_source_allowed(NetworkStatusPort network) noexcept {
    if(!network_allowed())return false;
    if(wifi_state_!=WifiSetupResult::committed)return true;
    const auto gated=admitted_network(wifi_network_);
    const bool raw=network.context==wifi_network_.context&&network.read==wifi_network_.read;
    const bool exported=network.context==gated.context&&network.read==gated.read;
    if(!raw&&!exported)return false;
    return observe_confirmed_network().has_value();
}
NetworkStatusPort CandidateApplication::admitted_network(NetworkStatusPort network) noexcept {
    if(wifi_state_!=WifiSetupResult::committed)return network;
    // Both service and printer keep the exact identity gate, not the
    // underlying port. A later reconnect cannot reuse profile approval.
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<CandidateApplication*>(p)->confirmed_network(now);
    }};
}
WifiConnectionState CandidateApplication::wifi_connection_state() noexcept {
    using S=WifiConnectionState;
    if(closed_)return S::closed;
    if(busy_)return S::unavailable;
    Busy busy(busy_);
    return wifi_connection_raw();
}
std::optional<NetworkTick> CandidateNetworkTurn::next_wake(
    std::optional<NetworkTick> now,NetworkTick active_interval,NetworkTick monitor_interval) const noexcept {
    if(!requires_wake()||!now||!active_interval||active_interval>monitor_interval)return {};
    bool pending=wifi!=WifiConnectionState::testing&&
        (service_active||printer_http==PrinterHttpProgress::pending);
#ifdef ESP_PLATFORM
    pending=pending||(wifi==WifiConnectionState::admitted&&periodic==PeriodicPrinterProgress::pending);
#endif
    auto wake=platform_deadline(now,pending?active_interval:monitor_interval);
    auto clamp=[&](std::optional<NetworkTick> deadline) noexcept {
        if(deadline&&(!wake||*deadline<*wake))wake=std::max(*now,*deadline);
    };
    clamp(cleanup_deadline);
#ifdef ESP_PLATFORM
    if(wifi==WifiConnectionState::admitted)clamp(next_periodic_tick);
#endif
    return wake;
}
CandidateNetworkTurn CandidateApplication::poll_network_turn() noexcept {
    CandidateNetworkTurn result{};
    if(closed_){result.wifi=WifiConnectionState::closed;return result;}
    if(busy_)return result;
    // Each existing root operation owns its Busy guard. The serialized
    // caller must not interleave turns; there is no callback between them.
    // An already approved trial also needs its deadline and storage
    // consistency monitored when no display or setup UI is polling.
    // Poll may abort/clean up, but cannot confirm or initiate a trial.
    if(wifi_state_==WifiSetupResult::testing)(void)poll_wifi_setup();
    result.wifi=wifi_connection_state();
    if(result.wifi==WifiConnectionState::testing){
        if(wifi_setup_deadline_)result.cleanup_deadline=wifi_setup_deadline_;
        return result;
    }
    // The passive, unconfigured loopback fixture can already own an
    // explicitly started service or printer exchange. Drive only those
    // existing resources; this turn never grants a Wi-Fi admission.
    if(result.wifi!=WifiConnectionState::admitted&&result.wifi!=WifiConnectionState::unconfigured)return result;
    auto retired=[]() noexcept {
        CandidateNetworkTurn value{};value.wifi=WifiConnectionState::retired;return value;
    };
    if(service_.active())result.signed_exchange=step();
    else if(service_.running())(void)poll_idle();
    if(wifi_network_retired_)return retired();
#ifdef ESP_PLATFORM
    if(!manual_printer_allowed()){
        result.periodic=poll_periodic_printer();
        result.next_periodic_tick=next_printer_poll_tick();
    }else
#endif
    if(printer_.http_pending())result.printer_http=step_printer_http();
    // A later nested callback can be the first observer of shared loss.
    // Do not publish a signed claim or stale schedule from the earlier lane.
    if(wifi_network_retired_)return retired();
    result.service_running=service_.running();
    result.service_active=service_.active();
    result.cleanup_deadline=service_.cleanup_deadline();
    auto earlier=[&](NetworkTick deadline) noexcept {
        if(deadline&&(!result.cleanup_deadline||deadline<*result.cleanup_deadline))
            result.cleanup_deadline=deadline;
    };
    if(printer_.http_pending())earlier(printer_.http_deadline_);
#ifdef ESP_PLATFORM
    using S=PrinterSchedule::State;
    if(printer_schedule_.state==S::waiting||printer_schedule_.state==S::pending)
        earlier(printer_schedule_.deadline);
#endif
    return result;
}
WifiConnectionState CandidateApplication::wifi_connection_raw() noexcept {
    using S=WifiConnectionState;
    if(!wifi_configured_)return S::unconfigured;
    switch(wifi_state_){
    case WifiSetupResult::testing:return S::testing;
    case WifiSetupResult::canceled:return S::canceled;
    case WifiSetupResult::unknown:return S::uncertain;
    case WifiSetupResult::committed:
        return observe_confirmed_network()?S::admitted:S::retired;
    default:return S::idle;
    }
}
WifiRestoreRecordState CandidateApplication::inspect_wifi_restore(bool approval) noexcept {
    using S=WifiRestoreRecordState;
    if(!wifi_setup_allowed(approval)||!wifi_credentials_||!wifi_stored_credentials_.configured())return S::refused;
    Busy busy(busy_);
    const auto selected=NvsWifiProfileBackend::read_existing();
    if(!selected)return S::selection_unavailable;
    const auto record=read_sealed_wifi_record();
    // Re-read selection across the independent storage boundary.
    if(NvsWifiProfileBackend::read_existing()!=selected)return S::selection_unavailable;
    if(!record)return S::record_unavailable;
    const auto hint=sealed_wifi_identity_hint(*record,wifi_stored_credentials_.domain);
    if(!hint)return S::malformed_or_foreign;
    if(*hint==WifiProfileRecord{})return S::empty_slot;
    if(std::all_of(record->begin()+32,record->begin()+56,[](auto b){return b==0;}))return S::malformed_or_foreign;
    if(hint->generation<selected->generation)return S::older_header_unverified;
    if(hint->generation>selected->generation)return S::future_header_unverified;
    if(*hint!=*selected)return S::conflicting_header_unverified;
    return S::matching_header_unverified;
}
NetworkStatusPort CandidateApplication::wifi_network_port() noexcept {
    if(busy_||closed_||!wifi_configured_||wifi_state_!=WifiSetupResult::committed)return {};
    Busy busy(busy_);
    if(!observe_confirmed_network())return {};
    // An exported borrower may retain the port until this root closes.
    // No profile transaction may silently rebind that old borrower.
    network_used_=true;
    return admitted_network(wifi_network_);
}
void CandidateApplication::capture_wifi(WifiSetupResult result) noexcept {
    // A refused mismatched/unauthorized operation must not erase an active
    // transaction or a prior uncertain disposition.
    if(result==WifiSetupResult::refused)return;
    wifi_state_=result;
    // Observed committed-network loss is boot-lifetime sticky; no
    // transaction result may reset that admission barrier.
    if(result!=WifiSetupResult::testing){wifi_sequence_=0;wifi_setup_deadline_=0;}
}
bool CandidateApplication::wifi_setup_allowed(bool approval) const noexcept {
    using R=WifiSetupResult;
    return !busy_&&!closed_&&approval&&wifi_configured_&&!network_used_&&!wifi_network_retired_&&
        wifi_state_!=R::testing&&wifi_state_!=R::unknown&&!service_.running()&&
        modes_.view().stop_asserted()&&wifi_network_.context&&wifi_network_.read;
}
WifiSetupResult CandidateApplication::begin_wifi_setup(std::uint64_t sequence,
    std::uint64_t expected_generation,std::uint64_t profile,NetworkTick duration,bool approval) noexcept {
    if(!wifi_setup_allowed(approval)||wifi_credentials_)return WifiSetupResult::refused;
    Busy busy(busy_);
    return begin_wifi_raw(sequence,expected_generation,profile,duration);
}
WifiSetupResult CandidateApplication::begin_local_wifi_setup(std::uint64_t sequence,
    std::uint64_t expected_generation,std::uint64_t profile,NetworkTick duration,
    std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,bool approval) noexcept {
    return local_wifi_raw(sequence,expected_generation,profile,duration,ssid,password,approval,false);
}
WifiSetupResult CandidateApplication::begin_local_wifi_restore(std::uint64_t sequence,
    std::uint64_t expected_generation,std::uint64_t profile,NetworkTick duration,
    std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,bool approval) noexcept {
    return local_wifi_raw(sequence,expected_generation,profile,duration,ssid,password,approval,true);
}
WifiSetupResult CandidateApplication::local_wifi_raw(std::uint64_t sequence,
    std::uint64_t expected_generation,std::uint64_t profile,NetworkTick duration,
    std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,bool approval,bool restore) noexcept {
    using R=WifiSetupResult;
    if(!wifi_setup_allowed(approval)||!wifi_credentials_||!sequence||!expected_generation||!profile||
       !duration||!StationCredentialSlot::valid_input(ssid,password))return R::refused;
    Busy busy(busy_);
    constexpr NetworkTick maximum_credential_duration=60000000;
    const auto ttl=duration<maximum_credential_duration?duration:maximum_credential_duration;
    if(!wifi_credentials_->provision(profile,ssid,password,ttl,true))return R::refused;
    // WifiSetupOwner::start returns refused only before invoking stage.
    // Wipe unused input and allow a new explicit submission in that case;
    // consumed, expired, canceled or uncertain attempts remain terminal.
    const auto result=begin_wifi_raw(sequence,expected_generation,profile,duration,restore);
    if(result==R::refused)wifi_credentials_->discard_before_stage(profile);
    else wifi_credentials_->close();
    return result;
}
WifiSetupResult CandidateApplication::begin_wifi_raw(std::uint64_t sequence,
    std::uint64_t expected_generation,std::uint64_t profile,NetworkTick duration,bool restore) noexcept {
    using R=WifiSetupResult;
    const auto now=platform_monotonic_tick(),expiry=platform_deadline(now,duration);
    if(!expiry)return R::refused;
    const auto result=wifi_setup_.start({sequence,expected_generation,profile,*expiry,restore},now);
    if(result==R::testing){wifi_sequence_=sequence;wifi_setup_deadline_=*expiry;}
    capture_wifi(result);return result;
}
WifiSetupResult CandidateApplication::begin_stored_wifi_restore(std::uint64_t sequence,
    std::uint64_t expected_generation,std::uint64_t profile,NetworkTick duration,
    bool approval) noexcept {
    if(!expected_generation||!profile)return WifiSetupResult::refused;
    return stored_wifi_raw(sequence,WifiProfileRecord{expected_generation,profile},duration,approval);
}
WifiSetupResult CandidateApplication::begin_selected_wifi_restore(std::uint64_t sequence,
    NetworkTick duration,bool approval) noexcept {
    return stored_wifi_raw(sequence,std::nullopt,duration,approval);
}
WifiSetupResult CandidateApplication::stored_wifi_raw(std::uint64_t sequence,
    std::optional<WifiProfileRecord> requested,NetworkTick duration,bool approval) noexcept {
    using R=WifiSetupResult;
    if(!wifi_setup_allowed(approval)||!wifi_credentials_||!sequence||
       !duration||!wifi_stored_credentials_.configured())return R::refused;
    Busy busy(busy_);
    const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
    if(!deadline)return R::refused;
    const auto durable=NvsWifiProfileBackend::read_existing();
    const auto selected_at=platform_monotonic_tick();
    if(!durable||(requested&&*requested!=*durable)||
       !platform_within_deadline(selected_at,*start,*deadline))return R::refused;
    const auto selected=*durable;
    const auto profile=selected.profile;
    StationCredentials secret{};
    struct Wipe{StationCredentials& value;~Wipe(){sodium_memzero(&value,sizeof(value));}} wipe{secret};
    const auto domain=wifi_stored_credentials_.domain;
    SealedWifiCredentialKey key{};
    struct WipeKey{SealedWifiCredentialKey& value;~WipeKey(){sodium_memzero(value.data(),value.size());}} wipe_key{key};
    if(!wifi_stored_credentials_.resolve(wifi_stored_credentials_.context,domain,selected,*deadline,key)||
       std::all_of(key.begin(),key.end(),[](auto b){return b==0;}))return R::refused;
    const auto resolved=platform_monotonic_tick();
    if(!platform_within_deadline(resolved,*selected_at,*deadline)||
       !read_sealed_wifi_credentials(domain,selected,key,secret))return R::refused;
    sodium_memzero(key.data(),key.size());
    // The key provider and storage read are external boundaries. Refuse
    // any selection drift before exposing a credential to the trial slot.
    if(NvsWifiProfileBackend::read_existing()!=selected)return R::refused;
    const auto now=platform_monotonic_tick();
    if(!platform_within_deadline(now,*resolved,*deadline))return R::refused;
    const auto ttl=std::min<NetworkTick>(*deadline-*now,60000000);
    if(!wifi_credentials_->provision(profile,{secret.ssid.data(),secret.ssid_size},
        {secret.password.data(),secret.password_size},ttl,true))return R::refused;
    sodium_memzero(&secret,sizeof(secret));
    const auto staged=platform_monotonic_tick();
    const auto result=platform_within_deadline(staged,*now,*deadline)?
        wifi_setup_.start({sequence,selected.generation,profile,*deadline,true},staged):R::refused;
    if(result==R::testing){wifi_sequence_=sequence;wifi_setup_deadline_=*deadline;}
    capture_wifi(result);
    if(result==R::refused)wifi_credentials_->discard_before_stage(profile);
    else wifi_credentials_->close();
    return result;
}
WifiSetupResult CandidateApplication::confirm_wifi_setup(std::uint64_t sequence,bool approval) noexcept {
    using R=WifiSetupResult;
    if(busy_||closed_||!approval||wifi_state_!=R::testing||sequence!=wifi_sequence_)return R::refused;
    Busy busy(busy_);
    const auto result=wifi_setup_.confirm(sequence,platform_monotonic_tick(),
        {nullptr,[](void*) noexcept{return platform_monotonic_tick();}});
    capture_wifi(result);return result;
}
WifiSetupResult CandidateApplication::poll_wifi_setup() noexcept {
    if(busy_||closed_)return WifiSetupResult::refused;
    Busy busy(busy_);
    if(wifi_state_!=WifiSetupResult::testing)return wifi_state_;
    const auto result=wifi_setup_.poll(platform_monotonic_tick());
    capture_wifi(result);return result;
}
WifiSetupResult CandidateApplication::cancel_wifi_setup(std::uint64_t sequence) noexcept {
    using R=WifiSetupResult;
    if(busy_||closed_||wifi_state_!=R::testing||sequence!=wifi_sequence_)return R::refused;
    Busy busy(busy_);
    const auto result=wifi_setup_.cancel(sequence,platform_monotonic_tick());
    capture_wifi(result);return result;
}
bool CandidateApplication::prepare_network_recovery(bool approval) noexcept {
    if(busy_||closed_||!approval||!wifi_configured_||
       wifi_state_!=WifiSetupResult::committed||!wifi_network_retired_)return false;
    // Serialized owner: no callbacks before close acquires its Busy guard.
    // Never reset the retired flag or replace the context of old ports.
    close();
    return closed_&&!service_.running()&&!service_.active();
}
void CandidateApplication::stop() noexcept {
    if(busy_||closed_)return;
    Busy busy(busy_);stop_raw();
}
void CandidateApplication::close() noexcept {
    if(busy_||closed_)return;
    Busy busy(busy_);closed_=true;stop_raw();printer_.close();service_.close();
    if(wifi_credentials_)wifi_credentials_->close();
    // STOP and service retirement precede any optional profile cleanup.
    // Never leave a staged transaction silently abandoned on close.
    if(wifi_state_==WifiSetupResult::testing){
        const auto result=wifi_setup_.cancel(wifi_sequence_,platform_monotonic_tick());
        capture_wifi(result==WifiSetupResult::canceled?result:WifiSetupResult::unknown);
    }
}
}
#endif
