#pragma once
#include "esp_event.h"
struct esp_netif_t { unsigned identity{}; };
struct esp_ip4_addr_t { std::uint32_t addr{}; };
struct esp_netif_ip_info_t { esp_ip4_addr_t ip{},netmask{},gw{}; };
struct ip_event_got_ip_t { esp_netif_t* esp_netif{}; esp_netif_ip_info_t ip_info{}; bool ip_changed{}; };
enum esp_netif_dhcp_status_t { ESP_NETIF_DHCP_INIT,ESP_NETIF_DHCP_STARTED,ESP_NETIF_DHCP_STOPPED,ESP_NETIF_DHCP_STATUS_MAX };
extern esp_event_base_t const IP_EVENT;
enum { IP_EVENT_STA_GOT_IP=0,IP_EVENT_STA_LOST_IP=1 };
struct esp_netif_config_t { unsigned fixture{}; };
#define ESP_NETIF_DEFAULT_WIFI_STA() {1}
using esp_netif_callback_fn=esp_err_t(*)(void*);
extern "C" {
esp_err_t esp_netif_tcpip_exec(esp_netif_callback_fn,void*);
esp_err_t esp_netif_init();
esp_netif_t* esp_netif_new(esp_netif_config_t const*);
bool esp_netif_is_netif_up(esp_netif_t*);
esp_err_t esp_netif_get_ip_info(esp_netif_t*,esp_netif_ip_info_t*);
esp_err_t esp_netif_dhcpc_get_status(esp_netif_t*,esp_netif_dhcp_status_t*);
}
