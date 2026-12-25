#include "sdk_wifi_inbox.hpp"
#include "esp_wifi.h"
#include <type_traits>
namespace thm {
static_assert(std::is_convertible_v<decltype(&SdkWifiInbox::callback),esp_event_handler_t>);
SdkWifiInbox::SdkWifiInbox(esp_netif_t* expected) noexcept:expected_(expected){
    if(!expected_)inbox_.retire();
}
void SdkWifiInbox::publish(RawWifiNotice n) noexcept {
    portENTER_CRITICAL(&lock_);
    (void)inbox_.post(n);
    portEXIT_CRITICAL(&lock_);
}
void SdkWifiInbox::retire() noexcept {
    portENTER_CRITICAL(&lock_);
    inbox_.retire();
    portEXIT_CRITICAL(&lock_);
}
RawWifiSample SdkWifiInbox::take() noexcept {
    portENTER_CRITICAL(&lock_);
    auto const result=inbox_.take();
    portEXIT_CRITICAL(&lock_);
    return result;
}
RawWifiRead SdkWifiInbox::take_start_only() noexcept {
    portENTER_CRITICAL(&lock_);
    auto const result=inbox_.take_start_only();
    portEXIT_CRITICAL(&lock_);
    return result;
}
void SdkWifiInbox::callback(void* context,esp_event_base_t base,std::int32_t event,void* data) noexcept {
    // SDK guarantees the payload type for its own matching base/event ID;
    // no borrowed payload or SSID/BSSID escapes this callback.
    if(!context)return;
    auto& self=*static_cast<SdkWifiInbox*>(context);
    if(base==WIFI_EVENT){
        switch(event){
        case WIFI_EVENT_STA_START:
            self.publish({RawWifiKind::sta_start});break;
        case WIFI_EVENT_STA_CONNECTED:
            if(!data)self.retire();
            else self.publish({RawWifiKind::association});
            break;
        case WIFI_EVENT_STA_STOP:
        case WIFI_EVENT_STA_DISCONNECTED:
        case WIFI_EVENT_STA_AUTHMODE_CHANGE:
            self.retire();break;
        default:break;
        }
    }else if(base==IP_EVENT){
        if(event==IP_EVENT_STA_LOST_IP){self.retire();return;}
        if(event!=IP_EVENT_STA_GOT_IP)return;
        if(!data){self.retire();return;}
        auto const& ip=*static_cast<ip_event_got_ip_t const*>(data);
        if(ip.esp_netif!=self.expected_||!ip.ip_info.ip.addr){self.retire();return;}
        self.publish({RawWifiKind::ipv4,ip.ip_info.ip.addr,ip.ip_info.netmask.addr,
                      ip.ip_info.gw.addr,ip.ip_changed});
    }
}
}
