#pragma once
#include "thm/contracts.hpp"
namespace thm {
// Serialized host lifecycle observation, not a watchdog, measured task
// deadline, physical state or current permission. Unmeasured loss is unknown.
struct MockRuntimeHealth {
    Lifecycle state{Lifecycle::constructed};
    std::uint64_t completed_steps{};
    std::optional<std::uint64_t> lost_events{};
};
struct MockRuntimeHealthPort {
    void const* context{};
    std::optional<MockRuntimeHealth> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<MockRuntimeHealth> current() const noexcept {
        return context&&read?read(context):std::nullopt;
    }
};
}
