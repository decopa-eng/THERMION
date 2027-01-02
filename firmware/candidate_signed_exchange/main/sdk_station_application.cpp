#include "sdk_station_application.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
namespace thm::qualification {
SdkStationApplication::~SdkStationApplication(){close();}
bool SdkStationApplication::bind_existing(SdkStationApplicationConfig const& config,bool approval) noexcept {
    if(attempted_||closed_||!approval)return false;
    attempted_=true;
    if(!config.status_age||!config.diagnostic_session||!config.approval.context||
       !config.approval.check||!config.maximum_setup_duration||!config.maximum_trial_age||
       config.maximum_trial_age>config.maximum_setup_duration||
       (!config.stored_credentials.empty()&&!config.stored_credentials.configured())||
       (!config.printer_tls_trust.configured()&&(config.printer_tls_trust.context||
        config.printer_tls_trust.check||config.printer_tls_trust.claim||config.printer_tls_trust.finish))){
        close();return false;
    }
    auto* events=lifecycle_.claim_application();
    if(!events){close();return false;}
    owns_lifecycle_=true;
    // Both ports originate from the exact same collector; no caller can
    // substitute an independently timestamped or synthetic network source.
    witness_.emplace(*events,lifecycle_.witness());
    trial_.emplace(credentials_.port(),sdk_station_radio(),witness_->port());
    profile_.emplace(trial_->port());
    if(!profile_->open_existing(true)||lifecycle_.ready_events()!=events){close();return false;}
    app_.emplace(config.safety,config.numeric,config.status_age,config.diagnostic_session,
        config.storage,config.image_policy,CandidateWifiSetup{profile_->backend(),config.approval,
            events->port(),config.maximum_setup_duration,config.maximum_trial_age,&credentials_,config.stored_credentials,
            config.printer_tls_trust,{events,[](void* p) noexcept {return static_cast<StationEventQueue*>(p)->retired();}}},config.ota_target);
    return true;
}
CandidateApplication* SdkStationApplication::application() noexcept {
    return !closed_&&app_?&*app_:nullptr;
}
candidate::NetworkStatusPort SdkStationApplication::network() noexcept {
    auto* app=application();
    return app?app->wifi_network_port():candidate::NetworkStatusPort{};
}
CandidateNetworkTurn SdkStationApplication::poll_network_turn() noexcept {
    if(auto* app=application())return app->poll_network_turn();
    CandidateNetworkTurn result{};
    if(closed_)result.wifi=WifiConnectionState::closed;
    return result;
}
thm::LocalStopStatus SdkStationApplication::local_stop() noexcept {
    if(auto* app=application())return app->local_stop();
    return thm::LocalStopStatus::unavailable;
}
CandidateLocalDisplay SdkStationApplication::local_dashboard() noexcept {
    if(auto* app=application())return app->local_dashboard();
    return {};
}
void SdkStationApplication::close() noexcept {
    if(closed_)return;
    closed_=true;attempted_=true;
    if(app_)app_->close();
    if(profile_)profile_->close();
    credentials_.close();
    if(owns_lifecycle_)lifecycle_.retire();
}
thm::WifiTeardownPhase SdkStationApplication::begin_recovery_shutdown(std::uint64_t attempt,
    candidate::NetworkTick duration,bool approval,bool exclusive,bool consumers_retired) noexcept {
    using P=thm::WifiTeardownPhase;
    if(closed_||!owns_lifecycle_||!app_||!approval||!exclusive||!consumers_retired||
       !attempt||lifecycle_.teardown_phase()!=P::fresh)return P::failed;
    const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
    if(!deadline||!app_->prepare_network_recovery(true))return P::failed;
    // Close root, profile and credential slot before retiring publication.
    // The existing bounded lifecycle teardown still requires the external
    // producer receipt and ordered drain; no implicit reinitialization.
    close();
    return lifecycle_.begin_teardown_until(attempt,start,deadline,exclusive,consumers_retired);
}
thm::WifiTeardownPhase SdkStationApplication::begin_shutdown(std::uint64_t attempt,
    candidate::NetworkTick duration,bool exclusive,bool consumers_retired) noexcept {
    const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
    close();
    if(!owns_lifecycle_)return thm::WifiTeardownPhase::failed;
    return lifecycle_.begin_teardown_until(attempt,start,deadline,exclusive,consumers_retired);
}
}
#endif
