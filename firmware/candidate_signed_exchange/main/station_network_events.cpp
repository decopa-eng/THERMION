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
    if(lost_.load(std::memory_order_acquire))return false;
    if(!now||event==StationEvent::stream_lost){
        lost_.store(1,std::memory_order_release);return false;
    }
    const auto head=head_.load(std::memory_order_relaxed);
    const auto next=(head+1U)%slots;
    if(next==tail_.load(std::memory_order_acquire)){
        lost_.store(1,std::memory_order_release);return false;
    }
    queue_[head]={event,*now};
    head_.store(next,std::memory_order_release);
    return true;
}
std::optional<NetworkStatus> StationEventQueue::current(std::optional<NetworkTick> now) noexcept {
    if(!now){lost_.store(1,std::memory_order_release);return {};}
    if(lost_.load(std::memory_order_acquire))return {};
    auto tail=tail_.load(std::memory_order_relaxed);
    const auto head=head_.load(std::memory_order_acquire);
    // Bound work to the captured batch. Never publish a status while
    // a newer event is already queued or a timestamp is in the future.
    while(tail!=head){
        const auto entry=queue_[tail];
        if(entry.tick>*now)return {};
        (void)events_.consume(entry.event,entry.tick);
        tail=(tail+1U)%slots;
        tail_.store(tail,std::memory_order_release);
    }
    if(lost_.load(std::memory_order_acquire)||head_.load(std::memory_order_acquire)!=tail)return {};
    auto status=events_.port().current(now);
    if(lost_.load(std::memory_order_acquire)||head_.load(std::memory_order_acquire)!=tail)return {};
    return status;
}
NetworkStatusPort StationEventQueue::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<StationEventQueue*>(p)->current(now);
    }};
}
#ifdef ESP_PLATFORM
void SdkStationEvents::dispatch(void* context,esp_event_base_t base,std::int32_t event,void* payload) noexcept {
    if(context)(void)static_cast<SdkStationEvents*>(context)->consume(base,event,payload,platform_monotonic_tick());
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
