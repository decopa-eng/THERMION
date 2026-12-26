#pragma once
#include "thm/mock_modes.hpp"
#include "thm/mode_status_contracts.hpp"
namespace thm {
// Borrowed serialized observation of stored state only. Does not evaluate
// expiry, refresh authority, submit intent or grant a new mode.
[[nodiscard]] inline MockModeStatusPort mode_status_port(MockModes const& owner) noexcept {
    return {&owner,[](void const* p) noexcept -> std::optional<ModeView> {
        return static_cast<MockModes const*>(p)->view();
    }};
}
MockModeStatusPort mode_status_port(MockModes const&&)=delete;
}
