#include "thm/network_status_owner.hpp"
namespace thm::candidate {
bool NetworkStatusOwner::clock(std::optional<NetworkTick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){terminal_=true;retire();return false;}
    last_now_=now;
    if(current_&&*now-current_->observed_at>maximum_age_)retire();
    return true;
}
bool NetworkStatusOwner::submit(NetworkEvent e,std::optional<NetworkTick> now) noexcept {
    if(!clock(now)||!e.identity.link||e.identity.link<link_)return false;
    bool const fresh_link=e.identity.link>link_;
    if(fresh_link){retire();link_=e.identity.link;sequence_=address_=0;}
    if(!e.sequence||e.sequence<=sequence_)return false;
    sequence_=e.sequence;
    if(e.observed_at!=*now){retire();return false;}
    if(e.phase==LinkPhase::disconnected){retire();return !e.identity.address;}
    if(e.phase!=LinkPhase::associated&&e.phase!=LinkPhase::addressed){retire();return false;}
    if(retired_&&!fresh_link)return false;
    if(e.phase==LinkPhase::associated){
        if(e.identity.address){retire();return false;}
    }else{
        if(!e.identity.address||e.identity.address<address_||
            (e.identity.address==address_&&(!current_||current_->phase!=LinkPhase::addressed))){retire();return false;}
        address_=e.identity.address;
    }
    retired_=false;current_=e;return true;
}
std::optional<NetworkStatus> NetworkStatusOwner::current(std::optional<NetworkTick> now) noexcept {
    if(!clock(now)||!current_)return {};
    return NetworkStatus{current_->phase,current_->identity,*now,current_->observed_at};
}
NetworkStatusPort NetworkStatusOwner::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        return static_cast<NetworkStatusOwner*>(p)->current(now);
    }};
}
}
