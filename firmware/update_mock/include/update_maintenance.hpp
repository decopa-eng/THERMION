#pragma once
#include "update_contracts.hpp"
#include <optional>

namespace thm::update_mock {
inline constexpr std::uint32_t maintenance_revision=1;
// Independently supplied synthetic evidence only. No physical authority.
struct MaintenanceScope {
    Request request{};
    std::uint64_t boot_epoch{},maintenance_epoch{};
    constexpr bool operator==(MaintenanceScope const&) const noexcept=default;
};
struct MaintenanceEvidence {
    MaintenanceScope bound{};
    std::uint64_t observed_at{},valid_until{};
    Finding finding{};
};
struct MaintenanceContext {
    MaintenanceScope scope{};
    std::uint64_t now{};
    // Externally supplied historical generation floor, NOT a durable ledger.
    std::optional<std::uint64_t> generation_floor{};
    Finding floor_evidence{};
};
struct MaintenanceInputs {
    MaintenanceEvidence stopped{},heat_revoked{},thermal_safe{},storage_exclusive{},config_compatible{};
};
enum class MaintenanceResult : std::uint8_t {
    invalid_scope, generation_unavailable, stale_generation, evidence_unverified,
    evidence_scope_mismatch, evidence_time_invalid, fixture_conditions_observed
};
// Stateless negative/observation witness. Positive result is not a grant,
// lease, write permission, safety proof, or reusable authorization token.
[[nodiscard]] MaintenanceResult assess_maintenance(MaintenanceContext const&,
                                                   MaintenanceInputs const&) noexcept;
}
