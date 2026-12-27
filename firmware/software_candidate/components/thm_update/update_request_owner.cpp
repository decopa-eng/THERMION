#include "thm/update_request_owner.hpp"
namespace thm::candidate {
bool UpdateRequestOwner::verified(UpdateRequest const& r,std::optional<Tick> now) noexcept {
    auto b=boot_.current(now);auto v=transfer_.current(now);
    return now&&b&&v&&b->observed_at==*now&&v->observed_at==*now&&
        b->running==r.rollback&&b->validation==BootValidation::confirmed&&
        b->security==BootSecurity::verified&&b->rollback_eligible&&
        r.rollback.generation&&known_digest(r.rollback.digest)&&known_slot(r.rollback.slot)&&
        r.image.bytes&&r.image.layout&&known_digest(r.image.digest)&&
        known_slot(r.image.target)&&r.image.target!=r.rollback.slot&&r.image.digest!=r.rollback.digest&&
        v->image==r.image&&v->rollback==r.rollback&&v->integrity&&v->compatibility&&v->authorization;
}
std::optional<FlashTicket> UpdateRequestOwner::request(UpdateRequest const& r,std::optional<Tick> now) noexcept {
    if(ticket_){(void)poll(now);return {};}
    if(!verified(r,now))return {};
    ticket_=session_.begin(r.intent,now);
    if(ticket_)active_=r;
    return ticket_;
}
LeaseResult UpdateRequestOwner::poll(std::optional<Tick> now) noexcept {
    if(!ticket_||!active_)return LeaseResult::refused;
    bool ok=verified(*active_,now);
    auto status=session_.poll(now);
    if(!ok||status!=LeaseResult::held)return session_.cancel(now);
    return status;
}
LeaseResult UpdateRequestOwner::cancel(std::optional<Tick> now) noexcept {
    return ticket_?session_.cancel(now):LeaseResult::refused;
}
LeaseResult UpdateRequestOwner::complete(FlashTicket t,bool quiescent,std::optional<Tick> now) noexcept {
    if(!ticket_)return LeaseResult::refused;
    (void)poll(now);
    auto result=session_.complete(t,quiescent,now);
    if(result==LeaseResult::released){active_.reset();ticket_.reset();}
    return result;
}
UpdateRequestPort UpdateRequestOwner::port() & noexcept {
    return {this,[](void* p,UpdateRequest const& r,std::optional<Tick> now) noexcept{
        return static_cast<UpdateRequestOwner*>(p)->request(r,now);
    }};
}
}
