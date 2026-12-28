#pragma once
#include "thm/network_status.hpp"
#include <limits>
namespace thm::qualification {
// Microseconds in the current platform monotonic epoch. Not wall time,
// not persistent time and not a remotely synchronized clock. All owners
// consuming these ticks (including the provision and network owners)
// must use this unit and epoch. Never translate a remote expiry implicitly.
[[nodiscard]] std::optional<candidate::NetworkTick> platform_monotonic_tick() noexcept;
[[nodiscard]] constexpr std::optional<candidate::NetworkTick> platform_deadline(
    std::optional<candidate::NetworkTick> now,candidate::NetworkTick duration) noexcept {
    if(!now||!duration||duration>std::numeric_limits<candidate::NetworkTick>::max()-*now)return {};
    return *now+duration;
}
// A callback or SDK boundary may consume the remaining transaction budget.
// Preserve the original deadline and reject a missing/backward fresh clock.
[[nodiscard]] constexpr bool platform_within_deadline(std::optional<candidate::NetworkTick> now,
    candidate::NetworkTick floor,candidate::NetworkTick deadline) noexcept {
    return now&&*now>=floor&&*now<deadline;
}
}
