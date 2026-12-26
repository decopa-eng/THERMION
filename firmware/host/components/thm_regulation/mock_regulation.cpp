#include "thm/mock_regulation.hpp"
#include <algorithm>
namespace thm {
namespace {
// Arbitrary small test domain. Not product limits or tuned gains.
constexpr std::int32_t domain=10000;
constexpr Tick interval_domain=1000;
constexpr bool coordinate_valid(std::int32_t x) noexcept {
    return x>=-domain && x<=domain;
}
}
MockRegulation::MockRegulation(NumericMockConfig c) noexcept
    :config_(c),configured_(c.kp>=0&&c.kp<=domain&&c.ki>=0&&c.ki<=domain&&
        c.ceiling>0&&c.ceiling<=domain&&c.max_interval>0&&c.max_interval<=interval_domain) {}
void MockRegulation::reset_state() noexcept {
    integral_=0;
    last_step_.reset();
    reference_.reset();
}
NumericMockResult MockRegulation::evaluate(NumericMockInput const& in) noexcept {
    using S=NumericStatus;
    if(!configured_) return {S::invalid_config,0,0};
    if(!in.now || (last_now_&&*in.now<*last_now_)) clock_fault_=true;
    if(clock_fault_) {reset_state();return {S::terminal_clock,0,0};}
    last_now_=in.now;
    if(in.generation==0 || (generation_&&in.generation<*generation_)) {
        reset_state();return {S::invalid_input,0,0};
    }
    if(!generation_||in.generation!=*generation_) {
        generation_=in.generation;reset_state();
    }
    if(!coordinate_valid(in.reference)||!coordinate_valid(in.observation)) {
        reset_state();return {S::invalid_input,0,0};
    }
    if(!in.eligible||in.previous_request_denied) {
        reset_state();return {S::inhibited,0,0};
    }
    if(reference_ && *reference_!=in.reference) reset_state();
    if(!last_step_) {
        reference_=in.reference;
        last_step_=in.now;
        return {S::baseline,0,0};
    }
    auto const dt=*in.now-*last_step_;
    if(dt==0||dt>config_.max_interval) {
        reset_state();return {S::invalid_input,0,0};
    }
    last_step_=in.now;
    // Dimensionless fixture bounds: error <= 20000 in magnitude, gains
    // <= 10000, interval in [1,1000], integral always in [0,ceiling].
    // Clipping the per-tick increment to +/-ceiling before multiplying
    // preserves the final clamp: an increment beyond either bound already
    // reaches that bound for any admitted interval and prior integral.
    auto const error=in.reference-in.observation;
    auto const proportional=error*config_.kp;
    auto const upper=config_.ceiling;
    auto const previous=static_cast<std::int32_t>(integral_);
    auto const increment=std::clamp(error*config_.ki,-upper,upper);
    auto const candidate=std::clamp(previous+increment*static_cast<std::int32_t>(dt),std::int32_t{0},upper);
    // Suppress increases into upper saturation; negative error may drain
    // the nonnegative integral even when the lower bound is active.
    auto const trial=proportional+candidate;
    if(!(trial>upper&&candidate>previous))
        integral_=candidate;
    auto const bounded=std::clamp(proportional+static_cast<std::int32_t>(integral_),std::int32_t{0},upper);
    return {S::calculated_mock,static_cast<std::int32_t>(bounded),integral_};
}
MockRegulationBoundary::MockRegulationBoundary(NumericSnapshotConfig c) noexcept
    :config_(c),numeric_(c.numeric),configured_(c.config_generation!=0 &&
        c.sensor.chamber_id!=0 && c.sensor.element_id!=0 &&
        c.sensor.chamber_id!=c.sensor.element_id && c.sensor.epoch.mapping!=0 &&
        c.sensor.epoch.calibration!=0 && c.sensor.epoch.timebase!=0) {}
NumericBoundaryResult MockRegulationBoundary::evaluate(NumericSnapshotInput const& in) noexcept {
    using B=NumericBoundaryStatus;
    // Reject/reset using only the admitted generation, not an untrusted
    // rejected command's generation or reference. Denial is unconditional.
    auto finish=[&](B status) noexcept {
        auto const result=numeric_.evaluate({in.now,generation_.value_or(1),false,true,0,0});
        if(result.status==NumericStatus::invalid_config) status=B::invalid_config;
        return NumericBoundaryResult{status,result};
    };
    if(!configured_) return finish(B::invalid_config);
    if(!in.now || (last_now_ && *in.now<*last_now_)) clock_fault_=true;
    if(clock_fault_) return finish(B::terminal_clock);
    last_now_=in.now;
    if(in.config_generation!=config_.config_generation || in.mode.generation==0 ||
       (generation_ && in.mode.generation<*generation_) ||
       !coordinate_valid(in.reference) || in.gate.applied() || !in.gate.inhibited())
        return finish(B::invalid_context);
    auto const& snapshot=in.control;
    if(snapshot.status!=SnapshotStatus::coherent_mock ||
       snapshot.context.epoch!=config_.sensor.epoch ||
       snapshot.context.evaluated_at!=in.now)
        return finish(B::invalid_context);
    for(std::size_t i=0;i<snapshot.channels.size();++i) {
        if(!snapshot.channels[i]) return finish(B::invalid_sample);
        auto const& s=*snapshot.channels[i];
        auto const role=i==0?SensorRole::chamber:SensorRole::element;
        auto const id=i==0?config_.sensor.chamber_id:config_.sensor.element_id;
        if(s.role!=role || s.channel_id!=id || s.epoch!=config_.sensor.epoch ||
           s.sequence==0 || s.cohort==0 || !coordinate_valid(s.synthetic_mean) ||
           s.observed_at>*in.now || *in.now-s.observed_at>config_.sensor.maximum_age)
            return finish(B::invalid_sample);
        if(s.predecessor_sequence.has_value()!=s.predecessor_time.has_value())
            return finish(B::invalid_sample);
        if(s.predecessor_sequence && (*s.predecessor_sequence==0 ||
           *s.predecessor_sequence>=s.sequence || s.sequence-*s.predecessor_sequence!=1 ||
           *s.predecessor_time>=s.observed_at ||
           *in.now-*s.predecessor_time>config_.sensor.maximum_age))
            return finish(B::invalid_sample);
        auto const& prior=consumed_[i];
        if(prior && (s.sequence<=prior->sequence || s.cohort<=prior->cohort ||
           s.observed_at<=prior->observed_at)) return finish(B::replay_or_order);
    }
    auto const& a=*snapshot.channels[0];
    auto const& b=*snapshot.channels[1];
    auto const skew=a.observed_at>=b.observed_at?a.observed_at-b.observed_at:b.observed_at-a.observed_at;
    if(a.cohort!=b.cohort || skew>config_.sensor.maximum_skew)
        return finish(B::invalid_sample);
    generation_=in.mode.generation;
    // Commit both watermarks only for a structurally valid pair, including
    // denied/ineligible observations. STOP cannot make an old pair new.
    for(std::size_t i=0;i<snapshot.channels.size();++i) {
        auto const& s=*snapshot.channels[i];
        consumed_[i]=Watermark{s.sequence,s.cohort,s.observed_at};
    }
    if(in.mode.intent!=MockIntent::local_auto || !in.mode.ready || in.mode.terminal ||
       !in.mode.expires_at || *in.now>=*in.mode.expires_at || !in.safety_clear)
        return finish(B::mode_ineligible);
    // The current gate type always denies. No synthetic positive grant is wired.
    // Pass the actual filtered coordinate to the numeric module, which resets
    // on denial. This branch never emits a nonzero diagnostic coordinate.
    auto const result=numeric_.evaluate({in.now,in.mode.generation,true,
        true,in.reference,a.synthetic_mean});
    if(result.status==NumericStatus::invalid_config) return {B::invalid_config,result};
    if(result.status==NumericStatus::terminal_clock) return {B::terminal_clock,result};
    if(result.status!=NumericStatus::inhibited || result.bounded_coordinate!=0 || result.integral!=0)
        return finish(B::invalid_context);
    return {B::inhibited,result};
}
}
