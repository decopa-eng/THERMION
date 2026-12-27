#include "station_network_events.hpp"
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
#ifdef ESP_PLATFORM
bool SdkStationEvents::consume(esp_event_base_t base,std::int32_t event,void const* payload,
    std::optional<NetworkTick> now) noexcept {
    if(!station_)return stream_lost(now);
    if(base==WIFI_EVENT){
        switch(event){
        case WIFI_EVENT_STA_CONNECTED:return events_.consume(StationEvent::associated,now);
        case WIFI_EVENT_STA_START:
        case WIFI_EVENT_STA_DISCONNECTED:
        case WIFI_EVENT_STA_STOP:return events_.consume(StationEvent::disconnected,now);
        default:return false;
        }
    }
    if(base==IP_EVENT){
        if(event==IP_EVENT_STA_LOST_IP)return events_.consume(StationEvent::ipv4_lost,now);
        if(event==IP_EVENT_STA_GOT_IP){
            if(!payload)return stream_lost(now);
            auto const& ip=*static_cast<ip_event_got_ip_t const*>(payload);
            if(ip.esp_netif!=station_)return false;
            if(!ip.ip_info.ip.addr)return events_.consume(StationEvent::ipv4_lost,now);
            return events_.consume(StationEvent::ipv4_ready,now);
        }
    }
    return false;
}
#endif
}
