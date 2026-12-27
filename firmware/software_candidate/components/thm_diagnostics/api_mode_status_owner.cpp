#include "thm/api_mode_status_owner.hpp"
namespace thm::candidate {
namespace {
bool equal(thm::ModeView const& a,thm::ModeView const& b) noexcept {
    return a.intent==b.intent&&a.generation==b.generation&&a.ready==b.ready&&a.terminal==b.terminal&&a.expires_at==b.expires_at;
}
}
bool ApiModeStatusOwner::clock(std::optional<NetworkTick> now) noexcept {
    if(terminal_||!now||!age_||(last_now_&&*now<*last_now_)){terminal_=true;snapshot_.reset();return false;}
    last_now_=now;return true;
}
bool ApiModeStatusOwner::capture(thm::ModeEvidence const& e) noexcept {
    snapshot_.reset();if(!clock(e.now))return false;
    snapshot_=ModeStatusSnapshot{modes_.observe(e),*e.now};return true;
}
std::optional<ModeStatusSnapshot> ApiModeStatusOwner::read(std::optional<NetworkTick> now) noexcept {
    if(!clock(now)||!snapshot_)return {};
    auto const& s=*snapshot_;
    if(*now-s.captured_at>age_||!equal(modes_.view(),s.mode)||(s.mode.expires_at&&*now>=*s.mode.expires_at)){snapshot_.reset();return {};}
    return snapshot_;
}
ApiStatusPort ApiModeStatusOwner::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{return static_cast<ApiModeStatusOwner*>(p)->read(now);}};
}
}
