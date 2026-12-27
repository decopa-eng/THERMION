#include "thm/update_lease_session.hpp"
namespace thm::candidate {
std::optional<FlashTicket> UpdateLeaseSession::begin(Tick expiry,std::optional<Tick> now) noexcept {
    if(ticket_){(void)storage_.check(*ticket_,now);return {};}
    ticket_=storage_.acquire(expiry,now);
    if(ticket_&&!ticket_->sequence)ticket_.reset();
    return ticket_;
}
LeaseResult UpdateLeaseSession::status(std::optional<Tick> now) noexcept {
    return ticket_?storage_.check(*ticket_,now):LeaseResult::refused;
}
LeaseResult UpdateLeaseSession::interrupt(std::optional<Tick> now) noexcept {
    return ticket_?storage_.cancel(*ticket_,now):LeaseResult::refused;
}
LeaseResult UpdateLeaseSession::complete(FlashTicket t,bool q,std::optional<Tick> now) noexcept {
    if(ticket_!=t){
        if(ticket_)(void)storage_.check(*ticket_,now);
        return LeaseResult::refused;
    }
    auto result=storage_.complete(t,q,now);
    if(result==LeaseResult::released)ticket_.reset();
    return result;
}
}
