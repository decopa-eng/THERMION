#pragma once
#include <cstdint>
namespace thm {
// Target-mock refusal witness only. No raw pins, values, actuator capability,
// positive delivery or qualified indicator service.
enum class MockTargetHistory : std::uint8_t { unknown, historical, timed_history };
enum class MockTargetIndicatorResult : std::uint8_t { unavailable };
struct MockTargetIndicatorPort {
    void const* context{};
    MockTargetIndicatorResult (*present)(void const*,MockTargetHistory) noexcept{};
    [[nodiscard]] MockTargetIndicatorResult send(MockTargetHistory value) const noexcept {
        if(!context||!present)return MockTargetIndicatorResult::unavailable;
        switch(value){
        case MockTargetHistory::unknown:case MockTargetHistory::historical:
        case MockTargetHistory::timed_history:break;
        default:return MockTargetIndicatorResult::unavailable;
        }
        // Even a malformed callback result cannot establish delivery.
        (void)present(context,value);
        return MockTargetIndicatorResult::unavailable;
    }
};
}
