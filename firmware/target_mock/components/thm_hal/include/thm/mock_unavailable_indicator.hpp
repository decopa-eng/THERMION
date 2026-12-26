#pragma once
#include "thm/mock_hal.hpp"
#include "thm/target_indicator_contracts.hpp"
namespace thm {
// Explicit negative provider, borrowed from the actual unavailable HAL.
// No capability is minted even if a future HAL reports availability.
[[nodiscard]] inline MockTargetIndicatorPort unavailable_indicator_port(MockHal const& hal) noexcept {
    return {&hal,[](void const* p,MockTargetHistory) noexcept {
        (void)static_cast<MockHal const*>(p)->indicator_available();
        return MockTargetIndicatorResult::unavailable;
    }};
}
MockTargetIndicatorPort unavailable_indicator_port(MockHal const&&)=delete;
}
