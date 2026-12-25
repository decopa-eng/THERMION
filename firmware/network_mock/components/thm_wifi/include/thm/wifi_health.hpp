#pragma once
#include <cstdint>
namespace thm {
struct WifiIpv4Tuple {
    std::uint32_t address{},netmask{},gateway{};
    constexpr bool operator==(WifiIpv4Tuple const&) const noexcept=default;
};
struct WifiHealthSample {
    bool associated{},up_before{},ip_read{},up_after{};
    WifiIpv4Tuple ipv4{};
};
enum class WifiHealthVerdict : std::uint8_t { no_contradiction, revoke };
// Negative-only reconciliation of an already attributed live observation.
// Matching samples neither establish attribution nor prove continuous link
// liveness. Nonatomic provider calls can miss transitions between samples.
[[nodiscard]] constexpr WifiHealthVerdict inspect_wifi_health(WifiIpv4Tuple expected,
    WifiHealthSample sample) noexcept {
    return expected.address&&sample.associated&&sample.up_before&&sample.ip_read&&sample.up_after&&
        sample.ipv4==expected?WifiHealthVerdict::no_contradiction:WifiHealthVerdict::revoke;
}
}
