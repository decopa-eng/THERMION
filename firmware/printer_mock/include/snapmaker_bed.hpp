#pragma once
#include "printer_observation.hpp"
#include "snapmaker_identity.hpp"
#include <array>
#include <span>

namespace thm::printer_mock {
inline constexpr std::uint32_t snapmaker_bed_revision=1;
enum class BedLayout : std::uint8_t { unknown, j1_single, artisan_single, artisan_dual };
struct BedScope {
    Session session{};
    SnapmakerFamily family{};
    BedLayout layout{};
    Evidence qualified{};
    std::uint8_t module_key{};
    std::array<std::uint8_t,2> zone_ids{};
};
struct BedEnvelope {
    Session session{};
    Evidence integrity{},correlated{};
    // Externally decoded response result, separate from the bed body.
    std::uint8_t result{};
};
struct BedZone {
    std::uint8_t id{};
    std::int32_t reported_current_millicelsius{};
    std::int32_t reported_target_celsius{};
    constexpr bool operator==(BedZone const&) const noexcept=default;
};
enum class BedResult : std::uint8_t {
    invalid_scope, scope_mismatch, unverified, remote_error, malformed, decoded
};
struct BedObservation {
    BedResult result{};
    std::uint8_t count{};
    std::array<BedZone,2> zones{};
    // Opaque suffix only. Not a control mode or authorization.
    std::optional<std::uint8_t> reported_mode{};
};
// Source-specific bed body only. No SACP framing, clock/freshness claim,
// air temperature, job, thermal authority or physical compatibility.
[[nodiscard]] BedObservation decode_bed(BedScope const&,BedEnvelope const&,
                                       std::span<std::uint8_t const>) noexcept;
}
