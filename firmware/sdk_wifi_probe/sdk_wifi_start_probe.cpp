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
WifiStartPhase SdkWifiStartProbe::poll(std::uint64_t now) noexcept {
    if(phase_!=WifiStartPhase::checked_mode&&phase_!=WifiStartPhase::checking_return)return phase_;
    if(now<last_||now>=deadline_)return phase_=WifiStartPhase::failed;
    last_=now;
    if(phase_==WifiStartPhase::checked_mode){
        if(esp_wifi_start()!=ESP_OK)return phase_=WifiStartPhase::failed;
        return phase_=WifiStartPhase::checking_return;
    }
    return phase_=WifiStartPhase::start_returned;
}
}
