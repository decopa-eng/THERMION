#include "sdk_wifi_health.hpp"
#include "esp_wifi.h"
#include "esp_netif_net_stack.h"
#include "lwip/netif.h"
namespace thm {
namespace {
struct MembershipQuery {
    esp_netif_t* expected;
    WifiNetifMembership result{WifiNetifMembership::unavailable};
};
esp_err_t inspect_membership(void* context) noexcept {
    auto& q=*static_cast<MembershipQuery*>(context);
    auto* impl=static_cast<struct netif*>(esp_netif_get_netif_impl(q.expected));
    q.result=WifiNetifMembership::absent;
    if(impl){
        auto const index=netif_get_index(impl);
        // The allocated struct can have an index before insertion. Compare
        // the exact live list member, not just an index or a nonnull handle.
        if(index&&netif_get_by_index(index)==impl)q.result=WifiNetifMembership::listed;
    }
    return ESP_OK;
}
}
WifiNetifMembership sdk_wifi_netif_membership(esp_netif_t* netif) noexcept {
    if(!netif)return WifiNetifMembership::unavailable;
    MembershipQuery q{netif};
    // Synchronous TCP/IP context; caller retains the live netif.
    if(esp_netif_tcpip_exec(inspect_membership,&q)!=ESP_OK)return WifiNetifMembership::unavailable;
    return q.result;
}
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
