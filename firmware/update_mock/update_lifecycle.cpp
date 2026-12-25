#include "update_lifecycle.hpp"
#include <algorithm>

namespace thm::update_mock {
namespace {
constexpr bool active(Phase phase) noexcept {
    return phase==Phase::compatible||phase==Phase::transfer_observed||
           phase==Phase::selection_observed||phase==Phase::running_observed||
           phase==Phase::validation_observed;
}
}
Result Lifecycle::fail() noexcept {
    phase_=Phase::recovery_required;
    return Result::recovery_required;
}
Result Lifecycle::begin(Request const& r,Context const& c,Observation const& integrity,
                        Observation const& authorization,PriorObservation const& prior) noexcept {
    if(phase_!=Phase::idle)return Result::ignored;
    if(assess(r,c,integrity,authorization)!=Assessment::fixture_compatible||
       r.image.kind!=ImageKind::application||prior.bound!=r||
       prior.finding!=Finding::verified||prior.running.kind!=ImageKind::application||
       prior.running.target!=r.image.target||!prior.running.size||
       prior.running.size>c.capacity||prior.running==r.image||
       std::all_of(prior.running.digest.begin(),prior.running.digest.end(),[](auto b){return b==0;}))
        return Result::rejected;
    request_=r;prior_=prior.running;phase_=Phase::compatible;
    return Result::observed;
}
Result Lifecycle::record(Event const& e) noexcept {
    if(!active(phase_)||!request_)return Result::ignored;
    if(e.bound.generation<request_->generation&&e.bound.generation!=0)return Result::ignored;
    // At most five accepted events. No overflow and no duplicate/gap acceptance.
    if(e.bound!=*request_||e.sequence!=last_sequence_+1||
       e.finding!=Finding::verified)return fail();
    if(e.kind==EventKind::running){
        if(!e.running||*e.running!=request_->image)return fail();
    }else if(e.running)return fail();
    if(phase_==Phase::compatible&&e.kind==EventKind::transfer)phase_=Phase::transfer_observed;
    else if(phase_==Phase::transfer_observed&&e.kind==EventKind::selection)phase_=Phase::selection_observed;
    else if(phase_==Phase::selection_observed&&e.kind==EventKind::running)phase_=Phase::running_observed;
    else if(phase_==Phase::running_observed&&e.kind==EventKind::validation)phase_=Phase::validation_observed;
    else if(phase_==Phase::validation_observed&&e.kind==EventKind::confirmation)phase_=Phase::confirmation_observed;
    else return fail();
    last_sequence_=e.sequence;
    return Result::observed;
}
void Lifecycle::interrupt() noexcept {
    if(active(phase_))phase_=Phase::recovery_required;
}
Result Lifecycle::observe_prior(PriorObservation const& prior) noexcept {
    // Independent synthetic observation, not a rollback command or proof of durability.
    if(phase_!=Phase::recovery_required||!request_)return Result::ignored;
    if(prior.bound!=*request_||prior.finding!=Finding::verified||
       prior.running!=prior_)return Result::rejected;
    phase_=Phase::prior_running_observed;
    return Result::observed;
}
View Lifecycle::view() const noexcept {return {phase_,request_,last_sequence_};}
}
