#pragma once
#include "thm/sensor_contracts.hpp"
namespace thm {
// One serialized owner capture. Raw entries may be historical and invalid.
// No calibrated physical value, measured loss, or safety authority.
struct MockSensorHealthCapture {
    MockSnapshot raw{};
    MockControlSnapshot control{};
};
struct MockSensorHealthIdentity {
    SensorRole role{};
    std::uint32_t channel_id{};
    SensorEpoch epoch{};
    std::uint64_t sequence{},cohort{};
    Tick observed_at{};
    constexpr bool operator==(MockSensorHealthIdentity const&) const noexcept=default;
};
struct MockSensorHealthChannel {
    SampleStatus quality{SampleStatus::missing};
    std::optional<MockSensorHealthIdentity> last_raw{};
    std::optional<Tick> raw_age{};
    std::optional<MockSensorHealthIdentity> filtered{};
    std::optional<std::uint64_t> predecessor_sequence{};
    std::optional<Tick> predecessor_age{};
    // Unknown in this fixture; never infer zero loss or calibrated validity.
    std::optional<std::uint64_t> measured_loss{};
};
struct MockSensorHealthView {
    SnapshotStatus status{SnapshotStatus::incomplete_or_invalid};
    SnapshotContext context{};
    std::array<MockSensorHealthChannel,2> channels{};
};
}
