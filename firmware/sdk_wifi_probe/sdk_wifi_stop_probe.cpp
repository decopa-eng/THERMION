#include "sdk_wifi_stop_probe.hpp"
#include "esp_wifi.h"
namespace thm {
bool SdkWifiStopProbe::Ops::sta_only() noexcept {
    wifi_mode_t mode=WIFI_MODE_NULL;
    return netif&&esp_wifi_get_mode(&mode)==ESP_OK&&mode==WIFI_MODE_STA;
}
bool SdkWifiStopProbe::Ops::stop() noexcept {return esp_wifi_stop()==ESP_OK;}
bool SdkWifiStopProbe::Ops::netif_down() noexcept {return netif&&!esp_netif_is_netif_up(netif);}
WifiDhcpObservation SdkWifiStopProbe::Ops::dhcp() noexcept {
    esp_netif_dhcp_status_t status=ESP_NETIF_DHCP_STATUS_MAX;
    if(!netif||esp_netif_dhcpc_get_status(netif,&status)!=ESP_OK)return WifiDhcpObservation::unknown;
    switch(status){
    case ESP_NETIF_DHCP_INIT:return WifiDhcpObservation::initial;
    case ESP_NETIF_DHCP_STARTED:return WifiDhcpObservation::started;
    case ESP_NETIF_DHCP_STOPPED:return WifiDhcpObservation::stopped;
    default:return WifiDhcpObservation::unknown;
    }
}
WifiStopPhase SdkWifiStopProbe::request(std::uint64_t now,std::uint64_t deadline,
    bool exclusive_sta_owner) noexcept {
    Ops ops{netif_};return witness_.request(ops,now,deadline,exclusive_sta_owner);
}
WifiStopPhase SdkWifiStopProbe::poll(std::uint64_t now) noexcept {
    Ops ops{netif_};return witness_.poll(ops,now);
}
}
