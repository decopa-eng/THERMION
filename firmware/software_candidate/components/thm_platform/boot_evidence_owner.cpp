#include "thm/boot_evidence_owner.hpp"
namespace thm::candidate {
std::optional<BootEvidence> BootEvidenceOwner::current(std::optional<Tick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){terminal_=true;return {};}
    last_now_=now;
    auto e=source_.context&&source_.read?source_.read(source_.context):std::nullopt;
    if(!e||e->observed_at!=*now||!e->running.generation||!known_slot(e->running.slot)||
       !known_digest(e->running.digest))return {};
    switch(e->validation){
    case BootValidation::pending:case BootValidation::confirmed:case BootValidation::rejected:break;
    default:return {};
    }
    switch(e->security){
    case BootSecurity::unknown:case BootSecurity::verified:case BootSecurity::failed:break;
    default:return {};
    }
    if(prior_){
        if(e->running.generation<prior_->running.generation)return {};
        if(e->running.generation==prior_->running.generation){
            if(e->running!=prior_->running){terminal_=true;return {};}
            if(prior_->validation!=BootValidation::pending&&e->validation!=prior_->validation){
                terminal_=true;return {};
            }
            if(prior_->security==BootSecurity::failed&&e->security!=BootSecurity::failed){
                terminal_=true;return {};
            }
        }
    }
    prior_=e;return e;
}
BootEvidencePort BootEvidenceOwner::port() & noexcept {
    return {this,[](void* p,std::optional<Tick> now) noexcept{
        return static_cast<BootEvidenceOwner*>(p)->current(now);
    }};
}
}
