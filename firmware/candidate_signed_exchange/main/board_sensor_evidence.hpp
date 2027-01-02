#pragma once
#include "thm/mock_board.hpp"
#include "thm/mock_sensor_health_reader.hpp"
#include <array>
#include <cstdint>
#include <optional>

namespace thm::qualification {
// Opaque identities refer to reviewable records, never to pin numbers or
// calibrated values. Structural consistency is not authentication/qualification.
using EvidenceDigest = std::array<std::uint8_t,32>;
[[nodiscard]] constexpr bool present(EvidenceDigest const& digest) noexcept {
    for (auto byte : digest) if (byte) return true;
    return false;
}
struct BoardSensorIdentity {
    std::uint64_t board{}, variant{}, hardware_revision{};
    std::array<std::uint32_t,2> channels{};
    SensorEpoch epoch{};
    constexpr bool operator==(BoardSensorIdentity const&) const noexcept = default;
};
[[nodiscard]] constexpr bool complete(BoardSensorIdentity const& i) noexcept {
    return i.board && i.variant && i.hardware_revision && i.channels[0] &&
        i.channels[1] && i.channels[0]!=i.channels[1] &&
        i.epoch.mapping && i.epoch.calibration && i.epoch.timebase;
}
struct CalibrationEvidenceReference {
    std::uint32_t channel{};
    EvidenceDigest calibration_scope{}, uncertainty_report{}, independent_source{};
};
struct BoardSensorEvidence {
    BoardSensorIdentity identity{};
    EvidenceDigest board_variant_record{};
    std::array<CalibrationEvidenceReference,2> calibration{};
    Tick observed_at{};
};
enum class EvidenceDisposition : std::uint8_t { unavailable, inconsistent, stale, metadata_consistent_only };
[[nodiscard]] inline EvidenceDisposition inspect_board_sensor_record(
    BoardSensorIdentity const& expected, std::optional<BoardSensorEvidence> const& record,
    std::optional<Tick> now, Tick maximum_age) noexcept {
    using D=EvidenceDisposition;
    if (!complete(expected) || !record || !now) return D::unavailable;
    auto const& r=*record;
    if (!complete(r.identity) || r.identity!=expected || r.observed_at>*now)
        return D::inconsistent;
    if (!present(r.board_variant_record)) return D::unavailable;
    for (std::size_t i=0;i<r.calibration.size();++i) {
        auto const& c=r.calibration[i];
        if (c.channel!=expected.channels[i]) return D::inconsistent;
        if (!present(c.calibration_scope)||!present(c.uncertainty_report)||
            !present(c.independent_source)) return D::unavailable;
        // Different documents must be supplied, not one claimed as all three.
        if (c.calibration_scope==c.uncertainty_report ||
            c.calibration_scope==c.independent_source ||
            c.uncertainty_report==c.independent_source) return D::inconsistent;
    }
    return *now-r.observed_at>maximum_age ? D::stale : D::metadata_consistent_only;
}
struct MockEvidenceView {
    BoardView board{};
    std::optional<MockSensorHealthView> sensor{};
};
[[nodiscard]] inline MockEvidenceView inspect_mock_board_sensor(
    MockBoard const& board, MockSensorHealthCapture const& capture,
    MockSensorConfig const& expected, std::optional<Tick> now) noexcept {
    MockEvidenceView out{board.observe(),{}};
    // Actual mock board always remains unqualified. Reject any inconsistent
    // sensor metadata before returning the passive snapshot (no values).
    if (!now || !expected.chamber_id || !expected.element_id ||
        expected.chamber_id==expected.element_id) return out;
    auto v=inspect_mock_sensor_health(capture);
    if (!v || v->context.evaluated_at!=now || v->context.epoch!=expected.epoch ||
        v->status!=SnapshotStatus::coherent_mock) return out;
    for (std::size_t i=0;i<v->channels.size();++i) {
        auto const& ch=v->channels[i];
        if (!ch.last_raw||!ch.filtered||!ch.raw_age||
            ch.last_raw->channel_id!=(i==0?expected.chamber_id:expected.element_id)||
            *ch.raw_age>expected.maximum_age||
            (ch.predecessor_age && *ch.predecessor_age>expected.maximum_age)) return out;
    }
    auto a=*v->channels[0].raw_age,b=*v->channels[1].raw_age;
    if ((a>=b?a-b:b-a)>expected.maximum_skew) return out;
    out.sensor=v;
    return out;
}
}
