#include "thm/flash_completion_witness.hpp"
namespace thm::candidate {
FlashLeasePort FlashCompletionWitness::port() & noexcept {
    return {this,
        [](void* p,Tick expiry,std::optional<Tick> now) noexcept{
            auto& s=*static_cast<FlashCompletionWitness*>(p);
            auto ticket=s.owner_.acquire(expiry,now);
            if(ticket)s.receipt_.reset();
            return ticket;
        },
        [](void* p,FlashTicket t,std::optional<Tick> now) noexcept{
            return static_cast<FlashCompletionWitness*>(p)->owner_.check(t,now);
        },
        [](void* p,FlashTicket t,std::optional<Tick> now) noexcept{
            return static_cast<FlashCompletionWitness*>(p)->owner_.cancel(t,now);
        },
        [](void* p,FlashTicket t,bool q,std::optional<Tick> now) noexcept{
            auto& s=*static_cast<FlashCompletionWitness*>(p);
            s.receipt_.reset();
            auto state=s.owner_.check(t,now);
            auto result=s.owner_.complete(t,q,now);
            if(now&&result==LeaseResult::released&&(state==LeaseResult::held||state==LeaseResult::draining))
                s.receipt_=LeaseCompletionEvidence{t,*now,state==LeaseResult::held?
                    CompletionDisposition::held_release:CompletionDisposition::drained_release};
            return result;
        }};
}
LeaseCompletionEvidencePort FlashCompletionWitness::evidence() const & noexcept {
    return {this,[](void const* p) noexcept{
        return static_cast<FlashCompletionWitness const*>(p)->receipt_;
    }};
}
}
