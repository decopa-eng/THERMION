#include "sdk_wifi_start_probe.hpp"
#include "esp_wifi.h"
namespace thm {
WifiStartPhase SdkWifiStartProbe::request(std::uint64_t now,std::uint64_t deadline,
    bool exclusive_sta,bool initial_producers_quiescent,bool upstream_loss_accounted) noexcept {
    if(phase_!=WifiStartPhase::fresh)return phase_;
    if(!exclusive_sta||!initial_producers_quiescent||!upstream_loss_accounted||now>=deadline)
        return phase_=WifiStartPhase::failed;
    wifi_mode_t mode=WIFI_MODE_NULL;
    if(esp_wifi_get_mode(&mode)!=ESP_OK||mode!=WIFI_MODE_STA)return phase_=WifiStartPhase::failed;
    last_=now;deadline_=deadline;return phase_=WifiStartPhase::checked_mode;
}
WifiStartPhase SdkWifiStartProbe::poll(std::uint64_t now,bool start_notice) noexcept {
    if(phase_==WifiStartPhase::fresh||phase_==WifiStartPhase::failed)return phase_;
    if(now<last_)return phase_=WifiStartPhase::failed;
    last_=now;
    if(phase_==WifiStartPhase::start_observed){
        if(start_notice)phase_=WifiStartPhase::failed;
        return phase_;
    }
    if(now>=deadline_)return phase_=WifiStartPhase::failed;
    if(phase_==WifiStartPhase::checked_mode){
        if(start_notice||esp_wifi_start()!=ESP_OK)return phase_=WifiStartPhase::failed;
        return phase_=WifiStartPhase::checking_return;
    }
    // A callback may arrive inside esp_wifi_start. Only the successful
    // return plus a fresh clock poll can admit the raw start observation.
    return phase_=start_notice?WifiStartPhase::start_observed:WifiStartPhase::start_returned;
}
}
