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
    if(!last_step_) {last_step_=in.now;return {S::baseline,0,0};}
    auto const dt=*in.now-*last_step_;
    if(dt==0||dt>config_.max_interval) {
        reset_state();return {S::invalid_input,0,0};
    }
    last_step_=in.now;
    // All products bounded by the synthetic domain (2e4 * 1e4 * 1e3).
    auto const error=static_cast<std::int64_t>(in.reference)-in.observation;
    auto const proportional=error*config_.kp;
    auto const upper=static_cast<std::int64_t>(config_.ceiling);
    auto const candidate=std::clamp(integral_+error*config_.ki*static_cast<std::int64_t>(dt),std::int64_t{0},upper);
    // Conditional integration: never increase into upper saturation or
    // decrease into lower saturation. Opposite-direction recovery is allowed.
    auto const trial=proportional+candidate;
    if(!((trial>upper&&candidate>integral_)||(trial<0&&candidate<integral_)))
        integral_=candidate;
    auto const bounded=std::clamp(proportional+integral_,std::int64_t{0},upper);
    return {S::calculated_mock,static_cast<std::int32_t>(bounded),integral_};
}
}
