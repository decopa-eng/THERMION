#pragma once
#include "thm/sensor_contracts.hpp"
namespace thm {
// Single-threaded, bounded, two-channel synthetic observation service.
// Provider time passed explicitly; no real ADC, calibration or actuator.
// On a rejected observation the corresponding current channel is invalidated.
// A clock discontinuity is terminal for this instance; re-create with a new epoch.
class MockSensor final {
    struct Slot {
        std::optional<MockObservation> last{};
        SampleStatus status{SampleStatus::missing};
    };
    MockSensorConfig config_;
    std::array<Slot,2> slots_{};
    std::optional<Tick> last_now_{};
    bool configured_{};
    bool time_fault_{};
    [[nodiscard]] bool accept_time(std::optional<Tick> now) noexcept;
    [[nodiscard]] ChannelView view(std::size_t index, Tick now) const noexcept;
public:
    explicit MockSensor(MockSensorConfig config) noexcept;
    MockSensor(MockSensor const&) = delete;
    MockSensor& operator=(MockSensor const&) = delete;
    [[nodiscard]] SampleStatus submit(MockObservation const& sample, std::optional<Tick> now) noexcept;
    [[nodiscard]] MockSnapshot snapshot(std::optional<Tick> now) noexcept;
};
}
