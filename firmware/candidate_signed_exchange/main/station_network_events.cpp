#include "station_network_events.hpp"
#include "platform_clock.hpp"
#include <limits>
#include <algorithm>
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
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
    case StationEvent::started:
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
    const bool accepted=enqueue_checked(event,now,{});
    wake_.notify(); // lock released, even if publication was retired
    return accepted;
}
bool StationEventQueue::enqueue_association(std::span<std::uint8_t const> ssid,std::optional<NetworkTick> now) noexcept {
    const bool accepted=enqueue_checked(StationEvent::associated,now,ssid);
    wake_.notify();
    return accepted;
}
void StationEventQueue::retire_locked() noexcept {
    lost_=true;trial_ssid_.fill(0);trial_ssid_size_=0;snapshot_.reset();
}
StationStartEvidence StationEventQueue::start_evidence() noexcept {
    Guard guard(*this);
    if(lost_||pretrial_activity_||trial_||head_!=tail_)return StationStartEvidence::unavailable;
    if(!start_seen_)return StationStartEvidence::fresh;
    return last_read_&&start_tick_&&*start_tick_<=*last_read_?
        StationStartEvidence::observed:StationStartEvidence::unavailable;
}
std::optional<NetworkTick> StationEventQueue::first_start() noexcept {
    Guard guard(*this);
    if(lost_||pretrial_activity_||trial_||head_!=tail_||!start_seen_||
       !last_read_||!start_tick_||*start_tick_>*last_read_)return {};
    return start_tick_;
}
bool StationEventQueue::arm_trial(WifiSetupRequest const& request,std::span<std::uint8_t const> ssid,
    NetworkTick start) noexcept {
    Guard guard(*this);
    if(lost_||pretrial_activity_||trial_||head_!=tail_||snapshot_||
       (last_read_&&start<*last_read_)||(last_enqueued_&&start<*last_enqueued_)||
       !request.sequence||!request.expected_generation||!request.profile||start>=request.expiry||
       ssid.empty()||ssid.size()>trial_ssid_.size())return false;
    trial_=request;trial_start_=start;trial_ssid_size_=ssid.size();
    std::copy(ssid.begin(),ssid.end(),trial_ssid_.begin());return true;
}
bool StationEventQueue::enqueue_checked(StationEvent event,std::optional<NetworkTick> now,
    std::span<std::uint8_t const> ssid) noexcept {
    Guard guard(*this);
    if(lost_)return false;
    if(!now||event==StationEvent::stream_lost||
       static_cast<unsigned>(event)>static_cast<unsigned>(StationEvent::started)||
       (last_enqueued_&&*now<*last_enqueued_)||(last_read_&&*now<*last_read_)){
        retire_locked();return false;
    }
    last_enqueued_=now;
    if(!trial_){
        if(event==StationEvent::started&&!start_seen_&&!pretrial_activity_){
            start_seen_=true;start_tick_=now;
        }else{
            // Never allow a first-connect trial after ANY prior station
            // activity, even if its positive status later expires.
            pretrial_activity_=true;
        }
    }
    if(trial_){
        // No positive observation from a stale, repeated or foreign
        // association. Loss is terminal for this single attempt lane.
        if(*now<trial_start_||*now>=trial_->expiry){retire_locked();return false;}
        if(event==StationEvent::associated&&!trial_associated_&&
           ssid.size()==trial_ssid_size_&&std::equal(ssid.begin(),ssid.end(),trial_ssid_.begin())){
            trial_associated_=true;
            trial_ssid_.fill(0);trial_ssid_size_=0;
        }else if(event==StationEvent::ipv4_ready&&trial_associated_&&!trial_addressed_){
            trial_addressed_=true;trial_ip_=*now;
        }else{retire_locked();return false;}
    }
    const auto next=(head_+1U)%slots;
    if(next==tail_){retire_locked();return false;}
    queue_[head_]={event,*now};
    head_=next;
    return true;
}
std::optional<WifiTrialEvidence> StationEventQueue::trial_evidence() noexcept {
    Guard guard(*this);
    if(lost_||!trial_||!trial_addressed_||head_!=tail_||!snapshot_||
       snapshot_->phase!=LinkPhase::addressed||snapshot_->observed_at!=trial_ip_||
       !snapshot_->identity.link||!snapshot_->identity.address)return {};
    return WifiTrialEvidence{*trial_,snapshot_->identity,trial_ip_};
}
std::optional<NetworkStatus> StationEventQueue::current(std::optional<NetworkTick> now) noexcept {
    unsigned remaining{};
    {
        Guard guard(*this);
        if(lost_)return {};
        if(!now||(last_read_&&*now<*last_read_)){retire_locked();return {};}
        // Advance the read floor only on a completely consumed snapshot,
        // not a read that encounters a future event or an overlapping batch.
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
        if(!events_.consume(entry.event,entry.tick)){
            // The attributed first-connect lane requires every consumed
            // transition to agree with the network owner. A rejected
            // late IP (e.g. expired association) must retire the attempt,
            // not merely leave an unpublished trial receipt.
            // The unbound observation lane still allows a later fresh
            // association after an ordinary orphan IP observation.
            Guard guard(*this);
            if(trial_){retire_locked();return {};}
        }
    }
    {
        Guard guard(*this);
        if(lost_||head_!=tail_)return {};
    }
    auto status=events_.port().current(now);
    {
        Guard guard(*this);
        if(lost_||head_!=tail_)return {};
        snapshot_=status;last_read_=now;
    }
    return status;
}
NetworkStatusPort StationEventQueue::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<StationEventQueue*>(p)->current(now);
    }};
}
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
bool SdkStationEvents::attach_default() noexcept {
    if(attempted_)return false;
    attempted_=true;
    if(!station_||!events_.wake_valid()){(void)stream_lost({});return false;}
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
StationStartEvidence SdkStationEvents::start_evidence() noexcept {
    return attached_&&instance_?events_.start_evidence():StationStartEvidence::unavailable;
}
std::optional<NetworkTick> SdkStationEvents::first_start() noexcept {
    return attached_&&instance_?events_.first_start():std::nullopt;
}
bool SdkStationEvents::arm_trial(WifiSetupRequest const& r,std::span<std::uint8_t const> ssid,NetworkTick start) noexcept {
    return first_start().has_value()&&events_.arm_trial(r,ssid,start);
}
std::optional<WifiTrialEvidence> SdkStationEvents::trial_evidence() noexcept {
    return attached_&&instance_?events_.trial_evidence():std::nullopt;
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
        case WIFI_EVENT_STA_CONNECTED:{
            if(!payload)return stream_lost(now);
            const auto& connected=*static_cast<wifi_event_sta_connected_t const*>(payload);
            if(!connected.ssid_len||connected.ssid_len>sizeof(connected.ssid))return stream_lost(now);
            return events_.enqueue_association({connected.ssid,connected.ssid_len},now);
        }
        case WIFI_EVENT_STA_START:return events_.enqueue(StationEvent::started,now);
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
