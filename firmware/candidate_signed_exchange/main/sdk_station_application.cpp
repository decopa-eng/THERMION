#include "sdk_station_application.hpp"
#ifdef ESP_PLATFORM
namespace thm::qualification {
SdkStationApplication::~SdkStationApplication(){close();}
bool SdkStationApplication::bind_existing(SdkStationApplicationConfig const& config,bool approval) noexcept {
    if(attempted_||closed_||!approval)return false;
    attempted_=true;
    if(!config.status_age||!config.diagnostic_session||!config.approval.context||
       !config.approval.check||!config.maximum_setup_duration||!config.maximum_trial_age||
       config.maximum_trial_age>config.maximum_setup_duration||
       (!config.stored_credentials.empty()&&!config.stored_credentials.configured())){close();return false;}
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
            events->port(),config.maximum_setup_duration,config.maximum_trial_age,&credentials_,config.stored_credentials},config.ota_target);
    return true;
}
CandidateApplication* SdkStationApplication::application() noexcept {
    return !closed_&&app_?&*app_:nullptr;
}
candidate::NetworkStatusPort SdkStationApplication::network() noexcept {
    auto* app=application();
    return app?app->wifi_network_port():candidate::NetworkStatusPort{};
}
void SdkStationApplication::close() noexcept {
    if(closed_)return;
    closed_=true;attempted_=true;
    if(app_)app_->close();
    if(profile_)profile_->close();
    credentials_.close();
    if(owns_lifecycle_)lifecycle_.retire();
}
thm::WifiTeardownPhase SdkStationApplication::begin_shutdown(std::uint64_t attempt,
    candidate::NetworkTick duration,bool exclusive,bool consumers_retired) noexcept {
    close();
    if(!owns_lifecycle_)return thm::WifiTeardownPhase::failed;
    return lifecycle_.begin_teardown(attempt,duration,exclusive,consumers_retired);
}
}
#endif
