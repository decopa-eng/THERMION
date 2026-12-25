#pragma once
#include "thm/contracts.hpp"
#include <array>
#include <cstdint>
#include <optional>
namespace thm {
inline constexpr std::uint32_t sensor_contract_revision = 3;
// All identifiers, limits and values below are synthetic fixture data,
// not board channels, calibrated temperatures or qualified timing.
enum class SensorRole : std::uint8_t { chamber, element };
enum class Acquisition : std::uint8_t {
    valid, open_circuit, short_circuit, acquisition_failure, out_of_range, conversion_failure
};
enum class SampleStatus : std::uint8_t {
    missing, valid, open_circuit, short_circuit, acquisition_failure, out_of_range,
    conversion_failure, identity_mismatch, epoch_mismatch, replay_or_order,
    future_observation, stale, clock_invalid, malformed, configuration_invalid,
    before_epoch_start
};
struct SensorEpoch {
    std::uint64_t mapping{};
    std::uint64_t calibration{};
    std::uint64_t timebase{};
    constexpr bool operator==(SensorEpoch const&) const noexcept = default;
};
struct MockSensorConfig {
    std::uint32_t chamber_id{};
    std::uint32_t element_id{};
    SensorEpoch epoch{};
    Tick maximum_age{};
    Tick maximum_skew{};
};
struct MockObservation {
    SensorRole role{};
    std::uint32_t channel_id{};
    SensorEpoch epoch{};
    std::uint64_t sequence{};
    std::uint64_t cohort{};
    Tick observed_at{};
    Acquisition acquisition{Acquisition::acquisition_failure};
    std::int32_t synthetic_value{};
    std::uint32_t synthetic_uncertainty{};
};
struct ChannelView {
    SampleStatus status{SampleStatus::missing};
    std::optional<MockObservation> raw{};
};
enum class SnapshotStatus : std::uint8_t {
    configuration_invalid, clock_invalid, incomplete_or_invalid, incoherent, coherent_mock
};
// Identity of this evaluation, not a lease or evidence of current validity
// after the snapshot has been copied. Invalid configuration has no epoch;
// invalid time has no evaluated_at.
struct SnapshotContext {
    std::optional<SensorEpoch> epoch{};
    std::optional<Tick> evaluated_at{};
};
struct MockSnapshot {
    std::array<ChannelView,2> channels{};
    SnapshotStatus status{SnapshotStatus::incomplete_or_invalid};
    SnapshotContext context{};
    // A coherent mock never represents permission or a qualified measurement.
};
enum class RestartStatus : std::uint8_t {
    restarted, configuration_invalid, invalid_epoch, clock_invalid
};
// Derived control-only mock value; provenance points to the newest raw sample.
// No calibrated uncertainty or physical measurement is asserted.
struct FilteredMockChannel {
    SensorRole role{};
    std::uint32_t channel_id{};
    SensorEpoch epoch{};
    std::uint64_t sequence{};
    std::uint64_t cohort{};
    Tick observed_at{};
    std::int32_t synthetic_mean{};
    std::optional<std::uint64_t> predecessor_sequence{};
    std::optional<Tick> predecessor_time{};
};
struct MockControlSnapshot {
    SnapshotStatus status{SnapshotStatus::incomplete_or_invalid};
    std::array<std::optional<FilteredMockChannel>,2> channels{};
    SnapshotContext context{};
};
}
