#pragma once
#include "thm/mock_sensor.hpp"
#include "thm/sensor_health_contracts.hpp"
namespace thm {
// Explicit owner-side capture at a single evaluation tick. Snapshot evaluation
// updates the sensor timebase as usual; no diagnostic callback into the owner.
// Serialized use: no intervening submit or restart, no physical acquisition.
[[nodiscard]] inline MockSensorHealthCapture capture_mock_sensor_health(
    MockSensor& sensor,std::optional<Tick> now) noexcept {
    auto raw=sensor.snapshot(now);
    auto control=sensor.control_snapshot(now);
    return {raw,control};
}
}
