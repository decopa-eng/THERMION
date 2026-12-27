#include "thm/maintenance_session.hpp"
namespace thm::candidate {
bool MaintenanceSession::admissible(MaintenanceIntent t,std::optional<Tick> now) noexcept {
    auto live=modes_.current(now);
    bool safe=safety_.admitted(t,now);
    return now&&t.sequence&&t.mode_generation&&t.config_generation&&*now<t.expiry&&live==t&&safe;
}
std::optional<FlashTicket> MaintenanceSession::begin(MaintenanceIntent t,std::optional<Tick> now) noexcept {
    if(ticket_){(void)poll(now);return {};}
    if(!admissible(t,now)||t.sequence<=consumed_sequence_)return {};
    ticket_=lease_.begin(t.expiry,now);
    if(ticket_){intent_=t;consumed_sequence_=t.sequence;}
    return ticket_;
}
LeaseResult MaintenanceSession::poll(std::optional<Tick> now) noexcept {
    if(!ticket_||!intent_)return LeaseResult::refused;
    if(!admissible(*intent_,now))return lease_.interrupt(now);
    return lease_.status(now);
}
LeaseResult MaintenanceSession::cancel(std::optional<Tick> now) noexcept {
    return ticket_?lease_.interrupt(now):LeaseResult::refused;
}
LeaseResult MaintenanceSession::complete(FlashTicket ticket,bool quiescent,std::optional<Tick> now) noexcept {
    if(!ticket_)return LeaseResult::refused;
    (void)poll(now);
    auto result=lease_.complete(ticket,quiescent,now);
    if(result==LeaseResult::released){ticket_.reset();intent_.reset();}
    return result;
}
}
