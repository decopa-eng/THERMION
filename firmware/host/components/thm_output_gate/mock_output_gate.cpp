#include "thm/mock_output_gate.hpp"
namespace thm {
namespace {
constexpr bool valid(MockGateIdentity const& i) noexcept {
    return i.config!=0 && i.authority!=0 && i.sensor.mapping!=0 &&
           i.sensor.calibration!=0 && i.sensor.timebase!=0 && i.revision!=0;
}
constexpr bool regressed(MockGateIdentity const& old, MockGateIdentity const& now) noexcept {
    return now.config<old.config || now.authority<old.authority ||
        now.sensor.mapping<old.sensor.mapping ||
        now.sensor.calibration<old.sensor.calibration ||
        now.sensor.timebase<old.sensor.timebase || now.revision<old.revision ||
        (now.revision==old.revision && now!=old);
}
}
void MockOutputGate::retire_current_authority() noexcept {
    if(!last_identity_) {
        retire_first_valid_=true;
        return;
    }
    auto const generation=last_identity_->authority;
    if(!retired_authority_ || generation>*retired_authority_)
        retired_authority_=generation;
}
MockGateResult MockOutputGate::submit(MockGateRequest const& request) noexcept {
    return evaluate(&request);
}
MockGateResult MockOutputGate::observe() noexcept {
    return evaluate(nullptr);
}
MockGateResult MockOutputGate::evaluate(MockGateRequest const* request) noexcept {
    using R=MockGateReason;
    auto const now=clock_.now();
    if(!now || (last_now_ && *now<*last_now_)) time_fault_=true;
    if(time_fault_) return {R::clock_invalid};
    last_now_=now;
    if(identity_fault_) return {R::context_regressed};
    auto const ctx=context_.current();
    // Re-read the clock after the context provider. Even a mock provider
    // must not turn an evaluation at an earlier tick into current evidence.
    auto const after=clock_.now();
    if(!after || *after<*now) { time_fault_=true; return {R::clock_invalid}; }
    last_now_=after;
    if(!ctx) {
        retire_current_authority();
        retire_first_valid_=true;
        return {R::context_unavailable};
    }
    if(!valid(ctx->identity) || !ctx->evaluated_at || *ctx->evaluated_at!=*after) {
        retire_current_authority();
        retire_first_valid_=true;
        return {R::context_invalid};
    }
    if(last_identity_ && regressed(*last_identity_,ctx->identity)) {
        identity_fault_=true;
        return {R::context_regressed};
    }
    if(!last_identity_ || ctx->identity!=*last_identity_) {
        last_identity_=ctx->identity;
        last_sequence_.reset();
    }
    if(retire_first_valid_) {
        retire_current_authority();
        retire_first_valid_=false;
    }
    if(ctx->safety.stop_asserted) {
        retire_current_authority();
        return {R::stop_asserted};
    }
    if(ctx->safety.current!=0 || ctx->safety.latched!=0) {
        retire_current_authority();
        return {R::safety_fault};
    }
    if(ctx->feedback!=MockEvidence::satisfied) {
        retire_current_authority();
        return {R::feedback_invalid};
    }
    if(retired_authority_ && ctx->identity.authority<=*retired_authority_)
        return {R::retired_authority};
    if(!request) return {R::no_permit};
    if(!valid(request->identity) || request->sequence==0) return {R::malformed_request};
    if(request->identity!=ctx->identity) return {R::retired_identity};
    if(*after>=request->expires_at) return {R::expired_request};
    if(last_sequence_ && request->sequence<=*last_sequence_) return {R::replay};
    last_sequence_=request->sequence;
    // A consistent request is still denied. No backend exists.
    return {R::no_permit};
}
}
