#pragma once
#include "thm/gate_contracts.hpp"
namespace thm {
// Narrow borrowed request port, not an actuator capability.
// Absence denies the request; no cached result or automatic retry.
struct MockOutputRequestPort {
    void* context{};
    MockGateResult (*submit)(void*,MockGateRequest const&) noexcept{};
    [[nodiscard]] MockGateResult send(MockGateRequest const& request) const noexcept {
        if(!context||!submit)return {MockGateReason::context_unavailable};
        return submit(context,request);
    }
};
}
