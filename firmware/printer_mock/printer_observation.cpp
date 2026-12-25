#include "printer_observation.hpp"

namespace thm::printer_mock {
namespace {
constexpr bool known(Job j) noexcept {
    switch(j){
        case Job::off:case Job::idle:case Job::printing:case Job::paused:
        case Job::complete:case Job::fault:case Job::cancelled:case Job::stopped:return true;
        default:return false;
    }
}
constexpr bool known(std::int32_t) noexcept {return true;}
template<class T> FieldResult ingest(std::optional<Sample<T>>& slot,
    std::optional<Sample<T>> const& patch,bool supported,std::uint64_t now,std::uint64_t session_start) noexcept {
    if(!patch)return FieldResult::omitted;
    if(!supported||!patch->sequence||patch->observed_at>now||patch->observed_at<session_start||
       (slot&&(patch->sequence<=slot->sequence||patch->observed_at<slot->observed_at)))
        return FieldResult::ignored;
    auto next=*patch;
    bool const valid_value=next.kind==InputKind::value&&next.value&&known(*next.value);
    bool const valid_nonvalue=(next.kind==InputKind::null_value||next.kind==InputKind::invalid)&&!next.value;
    if(!valid_value&&!valid_nonvalue){
        next.kind=InputKind::invalid;next.value.reset();slot=next;
        return FieldResult::invalid;
    }
    slot=next;
    return next.kind==InputKind::invalid?FieldResult::invalid:FieldResult::accepted;
}
template<class T> FieldView<T> project(std::optional<Sample<T>> const& slot,
    bool supported,std::uint64_t now,std::uint64_t age) noexcept {
    if(!supported)return {FieldState::unsupported,{},{}};
    if(!slot)return {FieldState::missing,{},{}};
    if(now<slot->observed_at||now-slot->observed_at>=age)
        return {FieldState::stale,{},slot->observed_at};
    if(slot->kind==InputKind::null_value)return {FieldState::null_value,{},slot->observed_at};
    if(slot->kind==InputKind::invalid)return {FieldState::invalid,{},slot->observed_at};
    return {FieldState::value,slot->value,slot->observed_at};
}
}
bool Observer::clock(std::uint64_t now) noexcept {
    if(has_time_&&now<last_now_){retire();return false;}
    last_now_=now;has_time_=true;return true;
}
bool Observer::begin(Context const& c,std::uint64_t now) noexcept {
    if(!clock(now)||context_)return false;
    auto const& s=c.session;
    if(!s.generation||s.generation<=highest_generation_||!s.provider||!s.peer||
       !s.model||!s.firmware||c.identity!=Evidence::verified||
       c.capabilities!=Evidence::verified||
       (c.supported.job&&!c.job_max_age)||(c.supported.chamber_temperature&&!c.temperature_max_age))
        return false;
    context_=c;highest_generation_=s.generation;session_start_=now;return true;
}
void Observer::retire() noexcept {context_.reset();job_.reset();temperature_.reset();}
ApplyResult Observer::apply(Session const& s,Patch const& p,std::uint64_t now) noexcept {
    if(!context_||context_->session!=s)return {FieldResult::ignored,FieldResult::ignored};
    if(!clock(now))return {FieldResult::ignored,FieldResult::ignored};
    return {ingest(job_,p.job,context_->supported.job,now,session_start_),
        ingest(temperature_,p.chamber_millicelsius,context_->supported.chamber_temperature,now,session_start_)};
}
View Observer::observe(std::uint64_t now) noexcept {
    if(!clock(now)||!context_)return {};
    return {context_->session,project(job_,context_->supported.job,now,context_->job_max_age),
        project(temperature_,context_->supported.chamber_temperature,now,context_->temperature_max_age)};
}
}
