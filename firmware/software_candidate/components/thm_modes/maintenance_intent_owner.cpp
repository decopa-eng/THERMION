#include "thm/maintenance_intent_owner.hpp"
namespace thm::candidate {
std::optional<MaintenanceModeEvidence> MaintenanceIntentOwner::observe(std::optional<Tick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){
        terminal_=true;active_.reset();modes_.stop();return {};
    }
    last_now_=now;
    auto evidence=source_.context&&source_.read?source_.read(source_.context):std::nullopt;
    if(!evidence||evidence->mode.now!=now){
        active_.reset();modes_.stop();return {};
    }
    auto view=modes_.observe(evidence->mode);
    if(!view.stop_asserted()||view.terminal||!view.ready||!evidence->quiescent||
       !evidence->local_authorized||!evidence->mode.config_generation){
        active_.reset();return {};
    }
    if(active_&&(active_->mode_generation!=view.generation||
        active_->config_generation!=evidence->mode.config_generation||*now>=active_->expiry))
        active_.reset();
    return evidence;
}
std::optional<MaintenanceIntent> MaintenanceIntentOwner::request(MaintenanceIntent t,std::optional<Tick> now) noexcept {
    auto e=observe(now);
    if(!e||active_||!t.sequence||t.sequence<=last_sequence_||
       t.mode_generation!=modes_.view().generation||t.config_generation!=e->mode.config_generation||
       t.expiry<=*now)return {};
    last_sequence_=t.sequence;active_=t;return active_;
}
std::optional<MaintenanceIntent> MaintenanceIntentOwner::current(std::optional<Tick> now) noexcept {
    (void)observe(now);return active_;
}
MaintenanceIntentPort MaintenanceIntentOwner::port() & noexcept {
    return {this,[](void* p,std::optional<Tick> now) noexcept {
        return static_cast<MaintenanceIntentOwner*>(p)->current(now);
    }};
}
}
