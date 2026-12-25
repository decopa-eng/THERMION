#pragma once
#include "thm/contracts.hpp"
namespace thm {
inline constexpr std::uint32_t mode_mock_revision=1;
// Synthetic intent only, not a physical mode, permit or setpoint.
enum class MockIntent : std::uint8_t { stopped, manual_heat, local_auto, user_fan, drying };
enum class MockSource : std::uint8_t { local, remote, printer };
enum class ModeResult : std::uint8_t {
    admitted_mock, stopped, unavailable, stale_generation, replay,
    unsupported, invalid_request, expired, busy, terminal
};
struct ModeEvidence {
    std::optional<Tick> now{};
    std::uint64_t config_generation{};
    bool local_source_available{};
    bool safety_clear{};
};
struct ModeRequest {
    MockIntent intent{};
    MockSource source{};
    std::uint64_t generation{};
    std::uint64_t sequence{};
    Tick expires_at{};
};
struct ModeView {
    MockIntent intent{MockIntent::stopped};
    std::uint64_t generation{};
    bool ready{};
    bool terminal{};
    std::optional<Tick> expires_at{};
    [[nodiscard]] constexpr bool stop_asserted() const noexcept {
        return intent==MockIntent::stopped;
    }
};
}
