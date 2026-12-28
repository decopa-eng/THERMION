#pragma once
#include "thm/network_status.hpp"
namespace thm::candidate {
// Opaque profile reference only; credentials never cross this interface.
struct WifiProfileRecord {
    std::uint64_t generation{},profile{};
    constexpr bool operator==(WifiProfileRecord const&) const noexcept=default;
};
struct WifiSetupRequest {
    std::uint64_t sequence{},expected_generation{},profile{};
    NetworkTick expiry{};
    // Explicit first-connect reuse of the exact durable reference; never
    // automatic reconnect or implicit approval of previously used secrets.
    bool restore_existing{};
    constexpr bool operator==(WifiSetupRequest const&) const noexcept=default;
};
enum class WifiSetupAction : std::uint8_t { start,commit };
struct WifiSetupApproval {
    void* context{};
    bool (*check)(void*,WifiSetupAction,WifiSetupRequest const&,NetworkTick) noexcept{};
};
// Original attributed IP-event tick, not the approval/read time. The owner
// accepts a nonzero age only under explicit bounded policy, and requires
// the same timestamp and identity from the live network port.
struct WifiTrialEvidence {
    WifiSetupRequest request{};
    NetworkIdentity network{};
    NetworkTick observed_at{};
};
// Serialized trusted simulated backend. A false stage or commit result may
// have side effects. Abort only reports cleanup; the owner checks readback.
struct WifiSetupBackend {
    void* context{};
    std::optional<WifiProfileRecord> (*read)(void*) noexcept{};
    bool (*stage)(void*,WifiSetupRequest const&) noexcept{};
    std::optional<WifiTrialEvidence> (*trial)(void*) noexcept{};
    bool (*commit)(void*,WifiSetupRequest const&,WifiProfileRecord,WifiProfileRecord) noexcept{};
    bool (*abort)(void*,WifiSetupRequest const&) noexcept{};
};
enum class WifiSetupResult : std::uint8_t { refused,testing,committed,canceled,unknown };
struct WifiSetupPort {
    void* context{};
    WifiSetupResult (*start)(void*,WifiSetupRequest const&,std::optional<NetworkTick>) noexcept{};
    WifiSetupResult (*confirm)(void*,std::uint64_t,std::optional<NetworkTick>) noexcept{};
    WifiSetupResult (*cancel)(void*,std::uint64_t,std::optional<NetworkTick>) noexcept{};
    WifiSetupResult (*poll)(void*,std::optional<NetworkTick>) noexcept{};
};
}
