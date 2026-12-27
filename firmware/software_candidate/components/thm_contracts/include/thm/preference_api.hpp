#pragma once
#include "thm/network_status.hpp"
namespace thm::candidate {
// Non-actuating preferences only. No thermal, safety or raw storage fields.
enum class PreferenceOrigin : std::uint8_t { api, provisioning };
enum class PreferenceOperation : std::uint8_t { read, write };
struct DisplayPreference {
    bool enabled{};
    std::uint8_t detail{};
    constexpr bool operator==(DisplayPreference const&) const noexcept=default;
};
struct PreferenceRequest {
    std::uint64_t sequence{},expected_generation{};
    NetworkTick expiry{};
    PreferenceOperation operation{};
    DisplayPreference preference{};
    constexpr bool operator==(PreferenceRequest const&) const noexcept=default;
};
struct PreferenceSnapshot {
    std::uint64_t generation{};
    DisplayPreference preference{};
};
enum class PreferenceResult : std::uint8_t { refused, observed, unchanged, committed, not_committed, unknown, redacted };
struct PreferenceReply {
    PreferenceResult result{PreferenceResult::refused};
    std::optional<PreferenceSnapshot> snapshot{};
};
// Trusted local approval: repeatable exact-request check, not a wire credential.
struct PreferenceApproval {
    void* context{};
    bool (*check)(void*,PreferenceOrigin,PreferenceRequest const&,NetworkTick) noexcept{};
};
struct PreferencePort {
    void* context{};
    PreferenceReply (*submit)(void*,PreferenceRequest const&,std::optional<NetworkTick>) noexcept{};
};
class ApiPreferenceClient final {
    PreferencePort port_;
public:
    explicit ApiPreferenceClient(PreferencePort p) noexcept:port_(p){}
    [[nodiscard]] PreferenceReply submit(PreferenceRequest const&,std::optional<NetworkTick>) const noexcept;
};
class ProvisioningPreferenceClient final {
    PreferencePort port_;
public:
    explicit ProvisioningPreferenceClient(PreferencePort p) noexcept:port_(p){}
    [[nodiscard]] PreferenceReply submit(PreferenceRequest const&,std::optional<NetworkTick>) const noexcept;
};
}
