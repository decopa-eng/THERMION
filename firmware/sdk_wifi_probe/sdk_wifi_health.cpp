#include "sdk_wifi_health.hpp"
#include "esp_wifi.h"
namespace thm {
WifiHealthVerdict sdk_wifi_health(esp_netif_t* netif,WifiIpv4Tuple expected) noexcept {
    if(!netif||!expected.address)return WifiHealthVerdict::revoke;
    std::uint16_t aid{};
    if(esp_wifi_sta_get_aid(&aid)!=ESP_OK||!aid)return WifiHealthVerdict::revoke;
    if(!esp_netif_is_netif_up(netif))return WifiHealthVerdict::revoke;
    esp_netif_ip_info_t info{};
    if(esp_netif_get_ip_info(netif,&info)!=ESP_OK)return WifiHealthVerdict::revoke;
    return inspect_wifi_health(expected,{true,true,true,esp_netif_is_netif_up(netif),
        {info.ip.addr,info.netmask.addr,info.gw.addr}});
}
}
