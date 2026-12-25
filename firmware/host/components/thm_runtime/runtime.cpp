#include "thm/runtime.hpp"
#include <limits>
namespace thm {
Result Runtime::initialize() noexcept {
    if (state_ != Lifecycle::constructed) return Result::invalid_transition;
    auto const now = clock_.now();
    if (!now) {
        state_ = Lifecycle::faulted;
        return Result::invalid_transition;
    }
    last_ = *now;
    state_ = Lifecycle::initialized;
    return Result::ok;
}
Result Runtime::prepare() noexcept {
    if (state_ != Lifecycle::initialized) return Result::invalid_transition;
    auto const now = clock_.now();
    if (!now) { state_ = Lifecycle::faulted; return Result::invalid_transition; }
    if (*now < last_) { state_ = Lifecycle::faulted; return Result::clock_regressed; }
    last_ = *now;
    state_ = Lifecycle::ready;
    return Result::ok;
}
Result Runtime::start() noexcept {
    if (state_ != Lifecycle::ready) return Result::invalid_transition;
    auto const now = clock_.now();
    if (!now) { state_ = Lifecycle::faulted; return Result::invalid_transition; }
    if (*now < last_) { state_ = Lifecycle::faulted; return Result::clock_regressed; }
    last_ = *now;
    state_ = Lifecycle::running;
    return Result::ok;
}
Result Runtime::step() noexcept {
    if (state_ != Lifecycle::running) return Result::invalid_transition;
    auto const now = clock_.now();
    if (!now) { state_ = Lifecycle::faulted; return Result::invalid_transition; }
    if (*now < last_) { state_ = Lifecycle::faulted; return Result::clock_regressed; }
    if (steps_ == std::numeric_limits<std::uint64_t>::max()) {
        state_ = Lifecycle::faulted; return Result::exhausted;
    }
    last_ = *now;
    ++steps_;
    return Result::ok;
}
Result Runtime::request_stop() noexcept {
    if (state_ == Lifecycle::quiescing || state_ == Lifecycle::stopped) return Result::ok;
    if (state_ != Lifecycle::running && state_ != Lifecycle::ready && state_ != Lifecycle::initialized) return Result::invalid_transition;
    state_ = Lifecycle::quiescing;
    return Result::ok;
}
Result Runtime::finish_stop() noexcept {
    if (state_ == Lifecycle::stopped) return Result::ok;
    if (state_ != Lifecycle::quiescing) return Result::invalid_transition;
    state_ = Lifecycle::stopped;
    return Result::ok;
}
} // namespace thm
