#pragma once
#include "thm/thermal_intent_contracts.hpp"
namespace thm {
// Stateless diagnostic witness, not a heater state machine or output owner.
class MockHeater final {
    ThermalMockIdentity expected_;
public:
    explicit constexpr MockHeater(ThermalMockIdentity expected) noexcept:expected_(expected){}
    [[nodiscard]] HeaterIntentView evaluate(ThermalMockContext const& c) const noexcept;
};
}
