#pragma once
#include "thm/sensor_contracts.hpp"
#include <cstdint>
#include <optional>
namespace thm {
inline constexpr std::uint32_t safety_mock_revision=2;
// Host-only synthetic evidence. No actual hardware/thermal qualification.
enum class MockEvidence : std::uint8_t { unknown, satisfied, failed };
enum class MockFault : std::uint32_t {
    config=1U<<0, clock=1U<<1, snapshot=1U<<2, identity=1U<<3,
    age=1U<<4, coherence=1U<<5, chamber_bound=1U<<6, element_bound=1U<<7,
    deadline=1U<<8, cooling=1U<<9, protection=1U<<10, contradiction=1U<<11,
    restore=1U<<12, maintenance=1U<<13, authority=1U<<14,
    sensor_open=1U<<15, sensor_short=1U<<16, sensor_acquisition=1U<<17,
    sensor_range=1U<<18, sensor_conversion=1U<<19, incident_exhausted=1U<<20
};
using MockFaultMask=std::uint32_t;
[[nodiscard]] constexpr MockFaultMask fault_bit(MockFault f) noexcept {
    return static_cast<MockFaultMask>(f);
}
struct MockSafetyConfig {
    MockSensorConfig sensor{};
    std::uint64_t generation{};
    std::int32_t chamber_upper{}; // arbitrary synthetic coordinate
    std::int32_t element_upper{};
};
struct MockSafetyInput {
    std::optional<Tick> now{};
    MockSnapshot raw{};
    std::uint64_t config_generation{};
    std::uint64_t authority_generation{};
    bool stop_asserted{true};
    MockEvidence deadline{};
    MockEvidence cooling{};
    MockEvidence protection{};
    MockEvidence consistency{};
    MockEvidence fault_restore{};
    MockEvidence maintenance_clear{};
};
struct MockSafetyDecision {
    MockFaultMask current{};
    MockFaultMask latched{};
    bool stop_asserted{true};
    std::uint64_t incident{}; // instance-local; no durable identity implied
    // This slice has no permit type, minting operation, or backend.
    [[nodiscard]] constexpr bool inhibited() const noexcept { return true; }
};
enum class MockAcknowledge : std::uint8_t { refused, cleared_without_rearm };
}
