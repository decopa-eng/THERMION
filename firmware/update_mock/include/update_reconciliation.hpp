#pragma once
#include "update_checkpoint.hpp"

namespace thm::update_mock {
inline constexpr std::uint32_t reconciliation_revision=1;
// These values must come from separate sources in any future provider.
// Here they are synthetic observations; the function does not prove freshness.
struct RestartContext {
    std::uint64_t epoch{};
    Request expected_request{};
    ImageIdentity expected_prior{};
    TargetIdentity current_target{};
    Finding context_evidence{};
};
struct BootObservation {
    std::uint64_t epoch{};
    Request bound{};
    Finding finding{};
    ImageIdentity running{};
};
enum class Reconciliation : std::uint8_t {
    record_unavailable, record_conflict, context_unverified, historical_identity_mismatch,
    boot_unverified, boot_scope_mismatch, running_identity_mismatch,
    candidate_running_observed, prior_running_observed
};
// Conservative two-copy corroboration, not a journal-selection algorithm.
// No output is a confirmation, rollback result, permission, or resume token.
[[nodiscard]] Reconciliation reconcile_restart(std::span<std::uint8_t const> first,
    std::span<std::uint8_t const> second,RestartContext const&,
    BootObservation const&) noexcept;
}
