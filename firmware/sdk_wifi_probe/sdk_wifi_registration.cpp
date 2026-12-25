#include "sdk_wifi_registration.hpp"
#include "esp_wifi.h"
namespace thm {
namespace {
esp_event_base_t base(WifiHandlerLane lane) noexcept {
    return lane==WifiHandlerLane::wifi?WIFI_EVENT:IP_EVENT;
}
}
WifiAttachReceipt SdkWifiRegistration::Ops::add(WifiHandlerLane lane) noexcept {
    esp_event_handler_instance_t handle=nullptr;
    auto const status=esp_event_handler_instance_register(base(lane),ESP_EVENT_ANY_ID,
        &SdkWifiInbox::callback,&inbox,&handle);
    return {status==ESP_OK,handle};
}
bool SdkWifiRegistration::Ops::remove(WifiHandlerLane lane,void* handle) noexcept {
    return esp_event_handler_instance_unregister(base(lane),ESP_EVENT_ANY_ID,handle)==ESP_OK;
}
WifiRegistrationPhase SdkWifiRegistration::attach() noexcept {
    Ops ops{inbox_};
    if(!valid_)return registration_.close(ops);
    return registration_.attach(ops);
}
WifiRegistrationPhase SdkWifiRegistration::close() noexcept {
    Ops ops{inbox_};return registration_.close(ops);
}
RawWifiRead SdkWifiRegistration::take_start_only() noexcept {
    if(registration_.phase()!=WifiRegistrationPhase::attached)return RawWifiRead::lost;
    return inbox_.take_start_only();
}
RawWifiSample SdkWifiRegistration::take() noexcept {
    if(registration_.phase()!=WifiRegistrationPhase::attached)return {RawWifiRead::lost,{}};
    return inbox_.take();
}
}
