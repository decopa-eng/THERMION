#include "snapmaker_sm2_status.hpp"

namespace thm::printer_mock {
namespace {
std::optional<Sm2CoarseState> classify(std::uint8_t code) noexcept {
    switch(code){
        case 0:return Sm2CoarseState::unclassified;
        case 3:return Sm2CoarseState::work_or_transition;
        case 4:return Sm2CoarseState::pause_or_transition;
        default:return {};
    }
}
}
bool Sm2StatusObserver::clock(std::uint64_t now) noexcept {
    if(has_time_&&now<last_now_){retire();return false;}
    last_now_=now;has_time_=true;return true;
}
bool Sm2StatusObserver::begin(Sm2Scope const& s,std::uint64_t now) noexcept {
    if(scope_)return false;
    auto const& id=s.session;
    if(!id.generation||id.generation<=generation_floor_||!id.provider||!id.peer||
       !id.model||!id.firmware||s.family!=SnapmakerFamily::sm2||
       s.representation!=Sm2Representation::controller_screen_status||
       s.qualified!=Evidence::verified||!s.max_age)return false;
    if(!clock(now))return false;
    scope_=s;generation_floor_=id.generation;session_start_=now;return true;
}
void Sm2StatusObserver::retire() noexcept {scope_.reset();sample_.reset();}
Sm2Result Sm2StatusObserver::apply(Sm2Sample const& s,std::uint64_t now) noexcept {
    if(!scope_||s.session!=scope_->session)return Sm2Result::ignored;
    if(!clock(now))return Sm2Result::retired;
    if(s.integrity!=Evidence::verified||s.status_available!=Evidence::verified||
       !s.sequence||s.observed_at<session_start_||s.observed_at>now||
       (sample_&&(s.sequence<=sample_->sequence||s.observed_at<sample_->observed_at))){
        retire();return Sm2Result::retired;
    }
    sample_=s;
    return Sm2Result::observed;
}
Sm2View Sm2StatusObserver::observe(std::uint64_t now) noexcept {
    if(!clock(now)||!scope_)return {};
    if(!sample_)return {scope_->session,{FieldState::missing,{},{}}};
    if(now-sample_->observed_at>=scope_->max_age)
        return {scope_->session,{FieldState::stale,{},sample_->observed_at}};
    auto const state=classify(sample_->screen_code);
    return {scope_->session,{state?FieldState::value:FieldState::invalid,state,sample_->observed_at}};
}
}
