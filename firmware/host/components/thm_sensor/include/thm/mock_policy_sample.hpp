#pragma once
#include "thm/mock_sensor.hpp"
#include "thm/policy_sample_contracts.hpp"
namespace thm {
// Borrowed serialized owner; read updates the existing sensor evaluation
// timebase. No new acquisition or physical measurement.
[[nodiscard]] inline MockPolicySamplePort policy_sample_port(MockSensor& owner) noexcept {
    return {&owner,[](void* p,std::optional<Tick> now) noexcept {
        return static_cast<MockSensor*>(p)->snapshot(now);
    }};
}
MockPolicySamplePort policy_sample_port(MockSensor&&)=delete;
}
