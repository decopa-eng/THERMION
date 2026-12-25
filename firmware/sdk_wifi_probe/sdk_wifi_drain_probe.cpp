#include "sdk_wifi_drain_probe.hpp"
#include "thm/wifi_marker_ids.hpp"
#include <type_traits>
namespace thm {
namespace {
ESP_EVENT_DEFINE_BASE(THM_WIFI_DRAIN_MARKER);
constinit WifiMarkerIds<> marker_ids{};
constinit portMUX_TYPE marker_lock=portMUX_INITIALIZER_UNLOCKED;
std::int32_t reserve_marker() noexcept {
    portENTER_CRITICAL(&marker_lock);
    auto const id=marker_ids.reserve();
    portEXIT_CRITICAL(&marker_lock);
    return id;
}
}
void SdkWifiDrainProbe::callback(void* context,esp_event_base_t base,std::int32_t id,void*) noexcept {
    if(!context||base!=THM_WIFI_DRAIN_MARKER)return;
    auto& self=*static_cast<SdkWifiDrainProbe*>(context);
    portENTER_CRITICAL(&self.lock_);
    self.fence_.marker(id);
    portEXIT_CRITICAL(&self.lock_);
}
WifiFencePhase SdkWifiDrainProbe::begin(std::uint64_t now,std::uint64_t deadline,
    bool producers_quiescent,bool handlers_closed) noexcept {
    static_assert(std::is_convertible_v<decltype(&SdkWifiDrainProbe::callback),esp_event_handler_t>);
    portENTER_CRITICAL(&lock_);
    if(fence_.phase()!=WifiFencePhase::fresh){
        auto const phase=fence_.phase();
        portEXIT_CRITICAL(&lock_);
        return phase;
    }
    portEXIT_CRITICAL(&lock_);
    // One control task per instance; global allocator lock is separate.
    // Failed operations burn their reservation; no lock is nested.
    auto const id=reserve_marker();
    portENTER_CRITICAL(&lock_);
    bool const armed=fence_.arm(id,now,deadline,producers_quiescent,handlers_closed);
    auto const phase=fence_.phase();
    portEXIT_CRITICAL(&lock_);
    if(!armed)return phase;
    esp_event_handler_instance_t handle=nullptr;
    auto const status=esp_event_handler_instance_register(THM_WIFI_DRAIN_MARKER,ESP_EVENT_ANY_ID,
        &SdkWifiDrainProbe::callback,this,&handle);
    if(status!=ESP_OK||!handle){
        uncertain_=status==ESP_OK||handle!=nullptr;
        portENTER_CRITICAL(&lock_);
        fence_.cancel();
        portEXIT_CRITICAL(&lock_);
        return WifiFencePhase::failed;
    }
    handler_=handle;
    // No borrowed payload and no payload allocation requested; zero queue
    // wait. SDK registration itself may block on the event-loop mutex.
    bool const posted=esp_event_post(THM_WIFI_DRAIN_MARKER,id,nullptr,0,0)==ESP_OK;
    portENTER_CRITICAL(&lock_);
    fence_.post_result(posted);
    auto const result=fence_.phase();
    portEXIT_CRITICAL(&lock_);
    return result;
}
WifiFencePhase SdkWifiDrainProbe::poll(std::uint64_t now) noexcept {
    portENTER_CRITICAL(&lock_);
    auto const result=fence_.poll(now);
    portEXIT_CRITICAL(&lock_);
    return result;
}
bool SdkWifiDrainProbe::close() noexcept {
    portENTER_CRITICAL(&lock_);
    fence_.cancel();
    portEXIT_CRITICAL(&lock_);
    if(handler_){
        if(esp_event_handler_instance_unregister(THM_WIFI_DRAIN_MARKER,ESP_EVENT_ANY_ID,handler_)!=ESP_OK)
            uncertain_=true;
        handler_=nullptr;
    }
    return !uncertain_;
}
}
