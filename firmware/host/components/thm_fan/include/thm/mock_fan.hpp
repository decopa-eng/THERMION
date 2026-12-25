#pragma once
#include "thm/thermal_intent_contracts.hpp"
namespace thm {
// Separate user and protective diagnostic dispositions, never an output.
class MockFan final {
    ThermalMockIdentity expected_;
public:
    explicit constexpr MockFan(ThermalMockIdentity expected) noexcept:expected_(expected){}
    [[nodiscard]] FanIntentView evaluate(ThermalMockContext const& c,
                                         ProtectiveCoolingAssessment const& p,
                                         std::optional<Tick> protective_now) const noexcept;
};
}
