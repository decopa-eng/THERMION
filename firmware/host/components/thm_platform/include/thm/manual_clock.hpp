#pragma once
#include "thm/contracts.hpp"
#include <limits>
namespace thm {
// Host synthetic clock. Single-threaded fixture; no hardware I/O.
class ManualClock final {
    Tick tick_{};
public:
    ManualClock() noexcept = default;
    ManualClock(ManualClock const&) = delete;
    ManualClock& operator=(ManualClock const&) = delete;
    ManualClock(ManualClock&&) = delete;
    ManualClock& operator=(ManualClock&&) = delete;
    [[nodiscard]] bool advance(Tick delta) noexcept {
        if (delta > std::numeric_limits<Tick>::max() - tick_) return false;
        tick_ += delta;
        return true;
    }
    [[nodiscard]] ClockPort port() const & noexcept {
        return {this, [](void const* p) noexcept { return static_cast<ManualClock const*>(p)->tick_; }};
    }
    ClockPort port() const && = delete;
};
} // namespace thm
