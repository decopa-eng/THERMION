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
// Borrowed serialized provider, valid only while its owner lives.
struct MockDeadlinePort {
    void* context{};
    MockDeadlineObservation (*read)(void*) noexcept{};
    [[nodiscard]] MockDeadlineObservation current() const noexcept {
        return context&&read?read(context):MockDeadlineObservation{};
    }
};
}
