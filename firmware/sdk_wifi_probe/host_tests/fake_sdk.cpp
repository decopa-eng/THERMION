#include "fake_sdk.hpp"
#include "freertos/FreeRTOS.h"
#include <cstdlib>
ESP_EVENT_DEFINE_BASE(WIFI_EVENT);
ESP_EVENT_DEFINE_BASE(IP_EVENT);
namespace fake {
State state{};
void reset(){if(state.lock_depth)std::abort();state={};}
void record(Call c){
    if(state.lock_depth||state.count==state.calls.size())std::abort();
    state.calls[state.count++]=c;
}
unsigned count(Call c){unsigned n=0;for(std::size_t i=0;i<state.count;++i)if(state.calls[i]==c)++n;return n;}
void deliver(esp_event_base_t base,std::int32_t id,void* data){
    if(state.lock_depth)std::abort();
    for(auto const& h:state.handlers)if(h.active&&h.base==base&&(h.id==ESP_EVENT_ANY_ID||h.id==id))h.fn(h.ctx,base,id,data);
}
void deliver_marker(std::int32_t id){deliver(state.posted_base,id);}
bool enqueue(esp_event_base_t base,std::int32_t id,ip_event_got_ip_t const* ip){
    if(state.lock_depth)std::abort();
    if(state.queue_count==state.queue.size())return false;
    auto& entry=state.queue[(state.queue_head+state.queue_count)%state.queue.size()];
    entry={base,id,ip?*ip:ip_event_got_ip_t{},ip!=nullptr};
    ++state.queue_count;return true;
}
bool dispatch_one(){
    if(state.lock_depth)std::abort();
    if(!state.queue_count)return false;
    auto entry=state.queue[state.queue_head];state.queue[state.queue_head]={};
    state.queue_head=(state.queue_head+1)%state.queue.size();--state.queue_count;
    deliver(entry.base,entry.id,entry.has_payload?&entry.ip:nullptr);
    return true;
}
Call lane(esp_event_base_t b,Call w,Call i,Call m){return b==WIFI_EVENT?w:b==IP_EVENT?i:m;}
}
void fake_enter(portMUX_TYPE* p){if(p->held||fake::state.lock_depth)std::abort();p->held=true;++fake::state.lock_depth;}
void fake_exit(portMUX_TYPE* p){if(!p->held||fake::state.lock_depth!=1)std::abort();p->held=false;--fake::state.lock_depth;}
extern "C" esp_err_t esp_event_handler_instance_register(esp_event_base_t b,std::int32_t id,esp_event_handler_t fn,void* ctx,esp_event_handler_instance_t* out){
    using namespace fake;
    record(lane(b,Call::add_wifi,Call::add_ip,Call::add_marker));
    if(!out||!fn||!ctx||id!=ESP_EVENT_ANY_ID)std::abort();
    ++state.adds;*out=nullptr;
    if(state.adds==state.add_fail_at)return ESP_FAIL;
    if(state.used==state.handlers.size())std::abort();
    auto& h=state.handlers[state.used++];h={b,id,fn,ctx,true};*out=&h;return ESP_OK;
}
extern "C" esp_err_t esp_event_handler_instance_unregister(esp_event_base_t b,std::int32_t id,esp_event_handler_instance_t handle){
    using namespace fake;
    record(lane(b,Call::remove_wifi,Call::remove_ip,Call::remove_marker));
    for(auto& h:state.handlers)if(&h==handle){
        if(!h.active||h.base!=b||h.id!=id)std::abort();
        ++state.removes;if(state.removes==state.remove_fail_at)return ESP_FAIL;
        h.active=false;return ESP_OK;
    }
    std::abort();
}
extern "C" esp_err_t esp_event_post(esp_event_base_t b,std::int32_t id,void const* data,std::size_t size,std::uint32_t ticks){
    using namespace fake;
    record(Call::post);
    if(!b||b==WIFI_EVENT||b==IP_EVENT||id<=0||data||size||ticks)std::abort();
    state.posted_base=b;state.posted_id=id;
    // Keep contradictory early-callback/failure injection for fail-closed
    // tests. Normal posts are queued and dispatched explicitly by tests.
    if(state.immediate){deliver_marker(id);return state.post_ok?ESP_OK:ESP_FAIL;}
    if(!state.post_ok)return ESP_FAIL;
    return enqueue(b,id)?ESP_OK:ESP_FAIL;
}
extern "C" esp_err_t esp_wifi_get_mode(wifi_mode_t* mode){fake::record(fake::Call::mode);*mode=fake::state.mode;return fake::state.mode_ok?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_wifi_stop(){fake::record(fake::Call::stop);return fake::state.stop_ok?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_wifi_sta_get_aid(std::uint16_t* aid){fake::record(fake::Call::aid);*aid=fake::state.aid;return fake::state.aid_ok?ESP_OK:ESP_FAIL;}
extern "C" bool esp_netif_is_netif_up(esp_netif_t* n){if(!n)std::abort();fake::record(fake::Call::up);return fake::state.up;}
extern "C" esp_err_t esp_netif_get_ip_info(esp_netif_t* n,esp_netif_ip_info_t* ip){if(!n)std::abort();fake::record(fake::Call::ip);*ip=fake::state.info;if(fake::state.flip_up_after_ip)fake::state.up=false;return fake::state.ip_ok?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_netif_dhcpc_get_status(esp_netif_t* n,esp_netif_dhcp_status_t* dhcp){if(!n)std::abort();fake::record(fake::Call::dhcp);*dhcp=fake::state.dhcp;return fake::state.dhcp_ok?ESP_OK:ESP_FAIL;}

namespace {
bool boot_step(fake::Call call,unsigned expected){
    fake::record(call);
    if(++fake::state.boot_calls!=expected)std::abort();
    return fake::state.boot_fail_at!=expected;
}
}
extern "C" esp_err_t esp_netif_init(){return boot_step(fake::Call::netif_init,1)?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_event_loop_create_default(){return boot_step(fake::Call::loop_create,2)?ESP_OK:ESP_FAIL;}
extern "C" esp_err_t esp_wifi_init(wifi_init_config_t const* cfg){
    if(!cfg||cfg->nvs_enable!=0)std::abort();
    return boot_step(fake::Call::driver_init,3)?ESP_OK:ESP_FAIL;
}
extern "C" esp_err_t esp_wifi_set_storage(wifi_storage_t s){
    if(s!=WIFI_STORAGE_RAM)std::abort();
    return boot_step(fake::Call::storage,4)?ESP_OK:ESP_FAIL;
}
extern "C" esp_err_t esp_wifi_set_mode(wifi_mode_t m){
    if(m!=WIFI_MODE_STA)std::abort();
    return boot_step(fake::Call::mode_set,5)?ESP_OK:ESP_FAIL;
}
extern "C" esp_netif_t* esp_netif_new(esp_netif_config_t const* cfg){
    if(!cfg)std::abort();
    return boot_step(fake::Call::netif_new,6)?&fake::state.boot_netif:nullptr;
}
extern "C" esp_err_t esp_netif_attach_wifi_station(esp_netif_t* p){
    if(p!=&fake::state.boot_netif)std::abort();
    return boot_step(fake::Call::netif_attach,7)?ESP_OK:ESP_FAIL;
}
extern "C" esp_err_t esp_wifi_set_default_wifi_sta_handlers(){
    return boot_step(fake::Call::default_handlers,8)?ESP_OK:ESP_FAIL;
}

extern "C" esp_err_t esp_wifi_start(){
    fake::record(fake::Call::start);
    if(fake::state.start_emit_notice)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
    if(fake::state.start_emit_ip){
        ip_event_got_ip_t ip{&fake::state.boot_netif,{{1},{2},{3}},true};
        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
    }
    return fake::state.start_ok?ESP_OK:ESP_FAIL;
}

extern "C" esp_err_t esp_netif_tcpip_exec(esp_netif_callback_fn fn,void* ctx){
    using namespace fake;
    record(Call::tcpip_exec);
    if(state.tcpip_context||!fn||!ctx)std::abort();
    if(!state.tcpip_ok)return ESP_FAIL;
    if(state.tcpip_skip)return ESP_OK;
    state.tcpip_context=true;
    auto const result=fn(ctx);
    state.tcpip_context=false;
    if(state.tcpip_notice_after)deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
    return result;
}
extern "C" void* esp_netif_get_netif_impl(esp_netif_t* n){
    using namespace fake;
    record(Call::netif_impl);
    if(!state.tcpip_context||!n||(state.membership_expected&&n!=state.membership_expected))std::abort();
    return state.impl_ok?&state.impl:nullptr;
}
extern "C" netif* netif_get_by_index(std::uint8_t index){
    using namespace fake;
    record(Call::netif_lookup);
    if(!state.tcpip_context||!index||index!=netif_get_index(&state.impl))std::abort();
    if(state.membership_mode==1)return &state.impl;
    if(state.membership_mode==2)return &state.other_impl;
    return nullptr;
}
