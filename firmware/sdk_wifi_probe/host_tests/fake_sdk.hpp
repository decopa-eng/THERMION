#pragma once
#include "esp_wifi.h"
#include "esp_netif.h"
#include "lwip/netif.h"
#include <array>
namespace fake {
enum class Call : unsigned { add_wifi,add_ip,add_marker,remove_wifi,remove_ip,remove_marker,
    mode,stop,up,dhcp,aid,ip,post,netif_init,loop_create,driver_init,storage,mode_set,netif_new,netif_attach,default_handlers,start,tcpip_exec,netif_impl,netif_lookup };
struct Handler {esp_event_base_t base{};std::int32_t id{};esp_event_handler_t fn{};void* ctx{};bool active{};};
// Minimal bounded FIFO with dispatch-time handler selection.
// Explicit single-thread scheduling; no actual SDK scheduling guarantees.
struct QueuedEvent {
    esp_event_base_t base{};
    std::int32_t id{};
    ip_event_got_ip_t ip{};
    bool has_payload{};
};
struct State {
    std::array<QueuedEvent,4> queue{};
    std::size_t queue_head{},queue_count{};
    std::array<Handler,8> handlers{};
    std::array<Call,128> calls{};
    std::size_t count{},used{};
    unsigned add_fail_at{},remove_fail_at{},adds{},removes{};
    bool post_ok{true},immediate{},mode_ok{true},stop_ok{true},aid_ok{true},ip_ok{true},dhcp_ok{true},up{true};
    bool flip_up_after_ip{},start_ok{true},start_emit_ip{},start_emit_notice{};
    wifi_mode_t mode{WIFI_MODE_STA};
    esp_netif_dhcp_status_t dhcp{ESP_NETIF_DHCP_STARTED};
    std::uint16_t aid{1};
    esp_netif_ip_info_t info{{1},{2},{3}};
    esp_event_base_t posted_base{};
    std::int32_t posted_id{};
    unsigned lock_depth{};
    bool tcpip_context{},tcpip_ok{true},tcpip_skip{},tcpip_notice_after{},impl_ok{true};
    unsigned membership_mode{}; // 0 absent, 1 exact, 2 other with same index
    netif impl{},other_impl{};
    esp_netif_t* membership_expected{};
    unsigned boot_fail_at{},boot_calls{};
    esp_netif_t boot_netif{7};
};
extern State state;
void reset();
void deliver(esp_event_base_t,std::int32_t,void* data=nullptr);
void deliver_marker(std::int32_t);
bool enqueue(esp_event_base_t,std::int32_t,ip_event_got_ip_t const* ip=nullptr);
bool dispatch_one();
unsigned count(Call);
}
