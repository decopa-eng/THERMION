#include "thm/configured_update_owner.hpp"
namespace thm::candidate {
bool ConfiguredUpdateOwner::clock(std::optional<Tick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){
        terminal_=true;status_.phase=MaintenancePhase::unknown;status_.running.reset();status_.evaluated_at.reset();
        if(active_)(void)update_.cancel(std::nullopt);
        return false;
    }
    last_now_=now;return true;
}
std::optional<FlashTicket> ConfiguredUpdateOwner::request(UpdateRequest const& r,std::optional<Tick> now) noexcept {
    if(!clock(now))return {};
    if(active_){(void)poll(now);return {};}
    // Do not overwrite an unresolved post-release boot history.
    if(released_||unresolved_release_)return {};
    status_={MaintenancePhase::refused,r,{},now,{}};
    if(!config_.compatible(r,now))return {};
    auto t=update_.request(r,now);
    if(t){status_.ticket=t;active_=true;status_.phase=MaintenancePhase::admitted_verified_transfer;}
    return t;
}
LeaseResult ConfiguredUpdateOwner::poll(std::optional<Tick> now) noexcept {
    if(!clock(now)||!active_||!status_.request)return LeaseResult::refused;
    status_.evaluated_at=now;
    bool compatible=config_.compatible(*status_.request,now);
    auto r=update_.poll(now);
    if(!compatible)r=update_.cancel(now);
    status_.phase=r==LeaseResult::held?MaintenancePhase::admitted_verified_transfer:
        r==LeaseResult::draining?MaintenancePhase::draining:MaintenancePhase::unknown;
    return r;
}
LeaseResult ConfiguredUpdateOwner::cancel(FlashTicket t,std::optional<Tick> now) noexcept {
    if(!clock(now)||!active_||status_.ticket!=t)return LeaseResult::refused;
    const auto result=update_.cancel(now);
    status_.evaluated_at=now;
    status_.phase=result==LeaseResult::draining?MaintenancePhase::draining:MaintenancePhase::unknown;
    return result;
}
LeaseResult ConfiguredUpdateOwner::complete(FlashTicket t,bool cleanup,std::optional<Tick> now) noexcept {
    if(!active_)return LeaseResult::refused;
    (void)poll(now);
    if(terminal_)return LeaseResult::refused;
    auto result=update_.complete(t,cleanup,now);
    if(result==LeaseResult::released){
        active_=false;
        // A drained transaction cannot establish a valid selected image.
        auto receipt=completion_.current();
        bool exact=now&&receipt&&receipt->ticket==t&&receipt->observed_at==*now;
        released_=exact&&receipt->disposition==CompletionDisposition::held_release&&status_.request&&
            config_.compatible(*status_.request,now);
        unresolved_release_=!released_&&(!exact||receipt->disposition!=CompletionDisposition::drained_release);
        status_.phase=released_?MaintenancePhase::lease_released:
            exact&&receipt->disposition==CompletionDisposition::drained_release?
                MaintenancePhase::drained_released:MaintenancePhase::unknown;
    }else if(result==LeaseResult::draining)status_.phase=MaintenancePhase::draining;
    return result;
}
bool ConfiguredUpdateOwner::selection_ready(UpdateRequest const& request,FlashTicket ticket,std::optional<Tick> now) noexcept {
    if(!clock(now)||active_||!released_||unresolved_release_||selected_||
       status_.phase!=MaintenancePhase::lease_released||status_.request!=request||status_.ticket!=ticket||
       *now>=request.intent.expiry||!config_.compatible(request,now))return false;
    const auto boot=boot_.current(now);
    return boot&&boot->observed_at==*now&&boot->running==request.rollback&&
        boot->security==BootSecurity::verified&&boot->validation==BootValidation::confirmed&&boot->rollback_eligible;
}
MaintenanceStatus ConfiguredUpdateOwner::observe(std::optional<Tick> now) noexcept {
    if(!clock(now))return status_;
    if(active_){(void)poll(now);return status_;}
    if(!released_||!status_.request||!status_.ticket)return status_;
    status_.evaluated_at=now;
    auto const& r=*status_.request;
    if(!selected_){
        auto s=selection_.context&&selection_.read?selection_.read(selection_.context):std::nullopt;
        if(!config_.compatible(r,now)){status_.phase=MaintenancePhase::unknown;return status_;}
        if(!s||s->ticket!=*status_.ticket||s->image!=r.image||s->observed_at!=*now)return status_;
        selected_=true;status_.phase=MaintenancePhase::selected;
        return status_;
    }
    auto b=boot_.current(now);
    status_.running.reset();
    // A borrowed boot port is not necessarily wrapped by BootEvidenceOwner.
    // Never restamp a stale/future sample or count malformed evidence as a
    // seen candidate (which would incorrectly establish rollback history).
    if(!b||b->observed_at!=*now||
       (b->security!=BootSecurity::verified&&b->security!=BootSecurity::unknown&&b->security!=BootSecurity::failed)||
       b->running.generation<=r.rollback.generation||!known_slot(b->running.slot)||
       !known_digest(b->running.digest)||
       (b->validation!=BootValidation::pending&&b->validation!=BootValidation::confirmed&&
        b->validation!=BootValidation::rejected)){
        status_.phase=MaintenancePhase::unknown;return status_;
    }
    // A direct borrowed port may bypass BootEvidenceOwner's continuity
    // checks. Reject older generations even after missing evidence, and
    // permanently quarantine contradictions within one boot generation.
    if(prior_boot_){
        if(b->running.generation<prior_boot_->running.generation){
            status_.phase=MaintenancePhase::unknown;return status_;
        }
        if(b->running.generation==prior_boot_->running.generation&&
           (b->running!=prior_boot_->running||
            (prior_boot_->validation!=BootValidation::pending&&b->validation!=prior_boot_->validation)||
            (prior_boot_->security==BootSecurity::failed&&b->security!=BootSecurity::failed))){
            terminal_=true;status_.phase=MaintenancePhase::unknown;return status_;
        }
    }
    // Preserve well-formed negative security evidence, but never publish
    // it as a candidate or count it toward rollback history.
    prior_boot_=b;
    if(b->security!=BootSecurity::verified){
        status_.phase=MaintenancePhase::unknown;return status_;
    }
    status_.running=b->running;
    if(b->running.slot==r.image.target&&b->running.digest==r.image.digest){
        candidate_seen_=true;
        switch(b->validation){
        case BootValidation::pending:status_.phase=MaintenancePhase::running_pending;break;
        case BootValidation::rejected:status_.phase=MaintenancePhase::running_rejected;break;
        case BootValidation::confirmed:
            status_.phase=config_.compatible(r,now)?MaintenancePhase::confirmed:MaintenancePhase::unknown;break;
        default:status_.phase=MaintenancePhase::unknown;break;
        }
    }else if(candidate_seen_&&b->running.slot==r.rollback.slot&&b->running.digest==r.rollback.digest&&
             b->validation==BootValidation::confirmed)
        status_.phase=config_.compatible(r,now)?MaintenancePhase::rolled_back:MaintenancePhase::unknown;
    else status_.phase=MaintenancePhase::unknown;
    return status_;
}
UpdateRequestPort ConfiguredUpdateOwner::request_port() & noexcept {
    return {this,[](void* p,UpdateRequest const& r,std::optional<Tick> now) noexcept{
        return static_cast<ConfiguredUpdateOwner*>(p)->request(r,now);
    }};
}
MaintenanceStatusPort ConfiguredUpdateOwner::status_port() & noexcept {
    return {this,[](void* p,std::optional<Tick> now) noexcept{
        auto const& status=static_cast<ConfiguredUpdateOwner*>(p)->status_;
        if(!now||status.evaluated_at!=now)return MaintenanceStatus{MaintenancePhase::unknown,{},{},now,{}};
        return status;
    }};
}
}
