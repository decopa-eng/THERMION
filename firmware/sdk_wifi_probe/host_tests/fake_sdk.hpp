#pragma once
#include "esp_wifi.h"
#include "esp_netif.h"
#include <array>
namespace fake {
enum class Call : unsigned { add_wifi,add_ip,add_marker,remove_wifi,remove_ip,remove_marker,
    mode,stop,up,dhcp,aid,ip,post };
struct Handler {esp_event_base_t base{};std::int32_t id{};esp_event_handler_t fn{};void* ctx{};bool active{};};
struct State {
    std::array<Handler,8> handlers{};
    std::array<Call,128> calls{};
    std::size_t count{},used{};
    unsigned add_fail_at{},remove_fail_at{},adds{},removes{};
    bool post_ok{true},immediate{},mode_ok{true},stop_ok{true},aid_ok{true},ip_ok{true},dhcp_ok{true},up{true};
    bool flip_up_after_ip{};
    wifi_mode_t mode{WIFI_MODE_STA};
    esp_netif_dhcp_status_t dhcp{ESP_NETIF_DHCP_STARTED};
    std::uint16_t aid{1};
    esp_netif_ip_info_t info{{1},{2},{3}};
    esp_event_base_t posted_base{};
    std::int32_t posted_id{};
    unsigned lock_depth{};
};
extern State state;
void reset();
void deliver(esp_event_base_t,std::int32_t,void* data=nullptr);
void deliver_marker(std::int32_t);
unsigned count(Call);
}
