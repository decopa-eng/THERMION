#include "thm/flash_lease_owner.hpp"
#include <limits>
namespace thm::candidate {
bool FlashLeaseOwner::observe(std::optional<Tick> now) noexcept {
    if(state_==LeaseState::terminal)return false;
    if(!now||(last_time_&&*now<*last_time_)){
        state_=LeaseState::terminal;return false;
    }
    last_time_=now;
    if(state_==LeaseState::held&&*now>=expiry_)state_=LeaseState::draining;
    return true;
}
std::optional<FlashTicket> FlashLeaseOwner::acquire(Tick expiry,std::optional<Tick> now) noexcept {
    if(!observe(now)||state_!=LeaseState::idle||expiry<=*now)return {};
    if(last_sequence_==std::numeric_limits<std::uint64_t>::max()){
        state_=LeaseState::terminal;return {};
    }
    ticket_=FlashTicket{++last_sequence_};expiry_=expiry;state_=LeaseState::held;
    return ticket_;
}
LeaseResult FlashLeaseOwner::check(FlashTicket t,std::optional<Tick> now) noexcept {
    if(!observe(now)||ticket_!=t)return LeaseResult::refused;
    return state_==LeaseState::held?LeaseResult::held:LeaseResult::draining;
}
LeaseResult FlashLeaseOwner::cancel(FlashTicket t,std::optional<Tick> now) noexcept {
    if(!observe(now)||ticket_!=t)return LeaseResult::refused;
    state_=LeaseState::draining;return LeaseResult::draining;
}
LeaseResult FlashLeaseOwner::complete(FlashTicket t,bool backend_quiescent,std::optional<Tick> now) noexcept {
    if(!observe(now)||ticket_!=t)return LeaseResult::refused;
    if(!backend_quiescent){
        state_=LeaseState::draining;return LeaseResult::draining;
    }
    ticket_.reset();expiry_=0;state_=LeaseState::idle;return LeaseResult::released;
}
FlashLeasePort FlashLeaseOwner::port() & noexcept {
    return {this,
        [](void* p,Tick expiry,std::optional<Tick> now) noexcept{return static_cast<FlashLeaseOwner*>(p)->acquire(expiry,now);},
        [](void* p,FlashTicket t,std::optional<Tick> now) noexcept{return static_cast<FlashLeaseOwner*>(p)->check(t,now);},
        [](void* p,FlashTicket t,std::optional<Tick> now) noexcept{return static_cast<FlashLeaseOwner*>(p)->cancel(t,now);},
        [](void* p,FlashTicket t,bool q,std::optional<Tick> now) noexcept{return static_cast<FlashLeaseOwner*>(p)->complete(t,q,now);}
    };
}
}
