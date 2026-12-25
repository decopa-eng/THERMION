#pragma once
#include "thm/sensor_contracts.hpp"
#include <cstdint>
#include <optional>
namespace thm {
inline constexpr std::uint32_t safety_mock_revision=1;
// Host-only synthetic evidence. No actual hardware/thermal qualification.
enum class MockEvidence : std::uint8_t { unknown, satisfied, failed };
enum class MockFault : std::uint32_t {
    config=1U<<0, clock=1U<<1, snapshot=1U<<2, identity=1U<<3,
    age=1U<<4, coherence=1U<<5, chamber_bound=1U<<6, element_bound=1U<<7,
    deadline=1U<<8, cooling=1U<<9, protection=1U<<10, contradiction=1U<<11,
    restore=1U<<12, maintenance=1U<<13, authority=1U<<14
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
    // This slice has no permit type, minting operation, or backend.
    [[nodiscard]] constexpr bool inhibited() const noexcept { return true; }
};
enum class MockAcknowledge : std::uint8_t { refused, cleared_without_rearm };
}
