#pragma once
#include "thm/contracts.hpp"
namespace thm {
// Host-only lifecycle witness. Not a supervisor, gate or physical controller.
// Clock provider must outlive this runtime; single-threaded use only.
class Runtime final {
    ClockPort clock_;
    Lifecycle state_{Lifecycle::constructed};
    Tick last_{};
    std::uint64_t steps_{};
public:
    explicit Runtime(ClockPort clock) noexcept : clock_(clock) {}
    Runtime(Runtime const&) = delete;
    Runtime& operator=(Runtime const&) = delete;
    [[nodiscard]] Lifecycle state() const noexcept { return state_; }
    [[nodiscard]] std::uint64_t steps() const noexcept { return steps_; }
    [[nodiscard]] Result initialize() noexcept;
    [[nodiscard]] Result prepare() noexcept;
    [[nodiscard]] Result start() noexcept;
    [[nodiscard]] Result step() noexcept;
    [[nodiscard]] Result request_stop() noexcept;
    [[nodiscard]] Result finish_stop() noexcept;
};
} // namespace thm
