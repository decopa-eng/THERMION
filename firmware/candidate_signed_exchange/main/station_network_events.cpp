#include "station_network_events.hpp"
#include "platform_clock.hpp"
#include <limits>
#ifdef ESP_PLATFORM
#include "esp_wifi.h"
#endif
namespace thm::qualification {
using namespace candidate;
bool StationNetworkEvents::clock(std::optional<NetworkTick> now) noexcept {
    if(terminal_||!now||(last_&&*now<*last_)){terminal_=true;associated_=false;return false;}
    last_=now;return true;
}
std::optional<NetworkStatus> StationNetworkEvents::current(std::optional<NetworkTick> now) noexcept {
    if(!clock(now))return {};
    auto status=owner_.current(now);
    if(!status)associated_=false;
    return status;
}
bool StationNetworkEvents::consume(StationEvent event,std::optional<NetworkTick> now) noexcept {
    if(!clock(now))return false;
    if(event==StationEvent::stream_lost){terminal_=true;associated_=false;return false;}
    (void)current(now); // Expired evidence cannot be renewed by a late IP event.
    constexpr auto max=std::numeric_limits<std::uint64_t>::max();
    NetworkEvent value{};
    switch(event){
    case StationEvent::associated:
        if(link_==max){terminal_=true;return false;}
        ++link_;address_=sequence_=0;
        value.phase=LinkPhase::associated;associated_=true;break;
    case StationEvent::ipv4_ready:
        if(!associated_)return false;
        if(address_==max){terminal_=true;return false;}
        ++address_;value.identity.address=address_;value.phase=LinkPhase::addressed;break;
    case StationEvent::disconnected:
    case StationEvent::ipv4_lost:
        associated_=false;
        if(!link_)return true;
        value.phase=LinkPhase::disconnected;break;
    default:terminal_=true;associated_=false;return false;
    }
    if(sequence_==max){terminal_=true;return false;}
    value.identity.link=link_;value.sequence=++sequence_;value.observed_at=*now;
    if(!owner_.submit(value,now)){terminal_=true;associated_=false;return false;}
    return true;
}
NetworkStatusPort StationNetworkEvents::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<StationNetworkEvents*>(p)->current(now);
    }};
}
bool StationEventQueue::enqueue(StationEvent event,std::optional<NetworkTick> now) noexcept {
    Guard guard(*this);
    if(lost_)return false;
    if(!now||event==StationEvent::stream_lost){lost_=true;return false;}
    const auto next=(head_+1U)%slots;
    if(next==tail_){lost_=true;return false;}
    queue_[head_]={event,*now};
    head_=next;
    return true;
}
std::optional<NetworkStatus> StationEventQueue::current(std::optional<NetworkTick> now) noexcept {
    unsigned remaining{};
    {
        Guard guard(*this);
        if(!now){lost_=true;return {};}
        if(lost_)return {};
        remaining=(head_+slots-tail_)%slots;
    }
    // At most eight entries from the initial batch. The lock covers one
    // queue entry at a time, never the owner transition or a provider.
    while(remaining){
        Entry entry{};
        {
            Guard guard(*this);
            if(lost_)return {};
            entry=queue_[tail_];
            if(entry.tick>*now)return {}; // leave future event queued
            tail_=(tail_+1U)%slots;
        }
        --remaining;
        (void)events_.consume(entry.event,entry.tick);
    }
    {
        Guard guard(*this);
        if(lost_||head_!=tail_)return {};
    }
    auto status=events_.port().current(now);
    {
        Guard guard(*this);
        if(lost_||head_!=tail_)return {};
    }
    return status;
}
NetworkStatusPort StationEventQueue::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<StationEventQueue*>(p)->current(now);
    }};
}
#ifdef ESP_PLATFORM
bool SdkStationEvents::attach_default() noexcept {
    if(attempted_)return false;
    attempted_=true;
    if(!station_){(void)stream_lost({});return false;}
    // One subscription avoids partial Wi-Fi/IP registration and its
    // rollback window. The SDK retains the caller-owned context pointer.
    const auto result=esp_event_handler_instance_register(
        ESP_EVENT_ANY_BASE,ESP_EVENT_ANY_ID,&SdkStationEvents::dispatch,this,&instance_);
    if(result!=ESP_OK||!instance_){(void)stream_lost({});return false;}
    attached_=true;
    return true;
}
std::optional<NetworkStatus> SdkStationEvents::current(std::optional<NetworkTick> now) noexcept {
    if(!attached_||!instance_)return {};
    return events_.port().current(now);
}
NetworkStatusPort SdkStationEvents::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<SdkStationEvents*>(p)->current(now);
    }};
}
bool SdkStationEvents::detach_default() noexcept {
    // Deny current and subsequently arriving events before touching the
    // SDK registry. Do not hold the queue guard across the SDK call.
    attempted_=true;
    attached_=false;
    (void)stream_lost({});
    if(!instance_)return true;
    if(esp_event_handler_instance_unregister(ESP_EVENT_ANY_BASE,ESP_EVENT_ANY_ID,instance_)!=ESP_OK)
        return false;
    instance_=nullptr;
    return true;
}
void SdkStationEvents::dispatch(void* context,esp_event_base_t base,std::int32_t event,void* payload) noexcept {
    if(!context)return;
    // A wildcard subscription receives unrelated events too. Avoid clock
    // reads and queue locks except for station connectivity transitions.
    if(base==WIFI_EVENT){
        if(event!=WIFI_EVENT_STA_CONNECTED&&event!=WIFI_EVENT_STA_START&&
           event!=WIFI_EVENT_STA_DISCONNECTED&&event!=WIFI_EVENT_STA_STOP)return;
    }else if(base==IP_EVENT){
        if(event!=IP_EVENT_STA_GOT_IP&&event!=IP_EVENT_STA_LOST_IP)return;
    }else return;
    (void)static_cast<SdkStationEvents*>(context)->consume(base,event,payload,platform_monotonic_tick());
}
bool SdkStationEvents::consume(esp_event_base_t base,std::int32_t event,void const* payload,
    std::optional<NetworkTick> now) noexcept {
    if(!station_)return stream_lost(now);
    if(base==WIFI_EVENT){
        switch(event){
        case WIFI_EVENT_STA_CONNECTED:return events_.enqueue(StationEvent::associated,now);
        case WIFI_EVENT_STA_START:
        case WIFI_EVENT_STA_DISCONNECTED:
        case WIFI_EVENT_STA_STOP:return events_.enqueue(StationEvent::disconnected,now);
        default:return false;
        }
    }
    if(base==IP_EVENT){
        if(event==IP_EVENT_STA_LOST_IP)return events_.enqueue(StationEvent::ipv4_lost,now);
        if(event==IP_EVENT_STA_GOT_IP){
            if(!payload)return stream_lost(now);
            auto const& ip=*static_cast<ip_event_got_ip_t const*>(payload);
            if(ip.esp_netif!=station_)return false;
            if(!ip.ip_info.ip.addr)return events_.enqueue(StationEvent::ipv4_lost,now);
            return events_.enqueue(StationEvent::ipv4_ready,now);
        }
    }
    return false;
}
#endif
}
