#pragma once
#include "thm/sensor_contracts.hpp"
namespace thm {
// Single-threaded, bounded, two-channel synthetic observation service.
// Provider time passed explicitly; no real ADC, calibration or actuator.
// On a rejected observation the corresponding current channel is invalidated.
// A clock discontinuity is latched until explicit restart with a newer epoch.
// Durable epoch ownership across destruction/process reset is not supplied.
class MockSensor final {
    struct Predecessor {
        std::uint64_t sequence{};
        Tick time{};
        std::int32_t value{};
    };
    struct Slot {
        std::optional<MockObservation> last{};
        SampleStatus status{SampleStatus::missing};
        std::optional<Predecessor> previous{};
    };
    MockSensorConfig config_;
    std::array<Slot,2> slots_{};
    std::optional<Tick> last_now_{};
    std::optional<Tick> epoch_start_{};
    bool configured_{};
    bool time_fault_{};
    [[nodiscard]] bool accept_time(std::optional<Tick> now) noexcept;
    [[nodiscard]] SampleStatus channel_status(std::size_t index, Tick now) const noexcept;
    [[nodiscard]] SnapshotStatus evaluate_pair(std::optional<Tick> now, SnapshotContext& context,
                                                std::array<SampleStatus,2>& statuses) noexcept;
public:
    explicit MockSensor(MockSensorConfig config) noexcept;
    MockSensor(MockSensor const&) = delete;
    MockSensor& operator=(MockSensor const&) = delete;
    [[nodiscard]] SampleStatus submit(MockObservation const& sample, std::optional<Tick> now) noexcept;
    [[nodiscard]] MockSnapshot snapshot(std::optional<Tick> now) noexcept;
    [[nodiscard]] MockControlSnapshot control_snapshot(std::optional<Tick> now) noexcept;
    [[nodiscard]] RestartStatus restart(SensorEpoch next, std::optional<Tick> now) noexcept;
};
}
