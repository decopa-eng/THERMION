#pragma once
#include "thm/contracts.hpp"
namespace thm {
// Synthetic one-window evidence, not a hardware watchdog or real-time bound.
enum class MockDeadlineStatus : std::uint8_t { missing, timely, late, expired, invalid };
struct MockDeadlineObservation {
    MockDeadlineStatus status{MockDeadlineStatus::invalid};
    std::optional<Tick> evaluated_at{};
    Tick exclusive_deadline{};
    std::optional<Tick> completed_at{};
};
}
