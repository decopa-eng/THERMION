#pragma once
#include "update_contracts.hpp"
#include <optional>

namespace thm::update_mock {
inline constexpr std::uint32_t lifecycle_revision=1;
enum class Phase : std::uint8_t {
    idle, compatible, transfer_observed, selection_observed, running_observed,
    validation_observed, confirmation_observed, recovery_required, prior_running_observed
};
enum class EventKind : std::uint8_t {
    transfer, selection, running, validation, confirmation
};
enum class Result : std::uint8_t { observed, rejected, ignored, recovery_required };
struct Event {
    Request bound{};
    std::uint64_t sequence{};
    EventKind kind{};
    Finding finding{};
    std::optional<ImageIdentity> running{};
};
struct PriorObservation {
    Request bound{};
    Finding finding{};
    ImageIdentity running{};
};
struct View {
    Phase phase{};
    std::optional<Request> request{};
    std::uint64_t last_sequence{};
};
// One-shot, serialized, in-memory witness. No backend or operation authority.
// A new instance is not a durable generation/replay ledger.
class Lifecycle final {
    Phase phase_{Phase::idle};
    std::optional<Request> request_{};
    ImageIdentity prior_{};
    std::uint64_t last_sequence_{};
    [[nodiscard]] Result fail() noexcept;
public:
    Lifecycle() noexcept=default;
    Lifecycle(Lifecycle const&)=delete;
    Lifecycle& operator=(Lifecycle const&)=delete;
    [[nodiscard]] Result begin(Request const&,Context const&,Observation const& integrity,
                              Observation const& authorization,PriorObservation const&) noexcept;
    [[nodiscard]] Result record(Event const&) noexcept;
    void interrupt() noexcept;
    [[nodiscard]] Result observe_prior(PriorObservation const&) noexcept;
    [[nodiscard]] View view() const noexcept;
};
}
