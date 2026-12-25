#pragma once
#include "thm/gate_contracts.hpp"
#include "thm/mode_contracts.hpp"
namespace thm {
inline constexpr std::uint32_t thermal_intent_mock_revision=2;
// Diagnostic fixture only. No output values, electrical signals or permits.
struct ThermalMockIdentity {
    std::uint64_t config{};
    SensorEpoch epoch{};
};
struct ThermalMockContext {
    std::optional<Tick> now{};
    std::optional<Tick> evaluated_at{};
    MockGateIdentity identity{};
    ModeView mode{};
    MockSafetyDecision safety{};
    MockGateResult gate{};
    MockEvidence cooling{};
    MockEvidence protection{};
};
enum class IntentDisposition : std::uint8_t {
    invalid_context, stopped, safety_inhibited, mode_ineligible,
    prerequisites_missing, boundary_denied, recorded_denied
};
struct HeaterIntentView {
    IntentDisposition disposition{IntentDisposition::invalid_context};
    std::optional<MockIntent> observed_intent{};
    [[nodiscard]] constexpr bool applied() const noexcept {return false;}
};
enum class CoolingNeed : std::uint8_t { unknown, not_required_mock, required_mock };
enum class CoolingDisposition : std::uint8_t {
    assessment_required, not_required_mock, prerequisites_missing, recorded_denied
};
// Independently supplied synthetic assessment; not derived from user mode,
// heating request, fan command, or unqualified temperature thresholds.
struct ProtectiveCoolingAssessment {
    std::uint64_t config{};
    SensorEpoch epoch{};
    std::optional<Tick> evaluated_at{};
    CoolingNeed need{};
    MockEvidence power{};
    MockEvidence thermal_basis{};
    MockEvidence fault_compatibility{};
};
struct FanIntentView {
    IntentDisposition user{IntentDisposition::invalid_context};
    CoolingDisposition protective{CoolingDisposition::assessment_required};
    CoolingNeed observed_need{CoolingNeed::unknown};
    // This host witness has no feedback provider: absence is not a stopped fan.
    [[nodiscard]] constexpr std::optional<bool> observed_rotation() const noexcept {return std::nullopt;}
    [[nodiscard]] constexpr std::optional<bool> observed_airflow() const noexcept {return std::nullopt;}
    [[nodiscard]] constexpr bool applied() const noexcept {return false;}
};
[[nodiscard]] constexpr bool valid_identity(ThermalMockIdentity i) noexcept {
    return i.config!=0 && i.epoch.mapping!=0 && i.epoch.calibration!=0 && i.epoch.timebase!=0;
}
[[nodiscard]] constexpr bool current_context(ThermalMockIdentity expected,
                                             ThermalMockContext const& c) noexcept {
    return valid_identity(expected) && c.now && c.evaluated_at==c.now &&
        c.identity.config==expected.config && c.identity.sensor==expected.epoch &&
        c.identity.authority!=0 && c.identity.authority==c.mode.generation &&
        c.identity.revision!=0 && !c.gate.applied() && c.gate.inhibited() &&
        c.safety.stop_asserted==c.mode.stop_asserted();
}
[[nodiscard]] constexpr bool active_mode(ThermalMockContext const& c) noexcept {
    return c.now && c.mode.ready && !c.mode.terminal &&
        c.mode.expires_at && *c.now<*c.mode.expires_at && !c.mode.stop_asserted();
}
}
