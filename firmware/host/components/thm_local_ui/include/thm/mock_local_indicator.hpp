#pragma once
#include "thm/mock_local_ui.hpp"
namespace thm {
// Host-only BIND-47 slice. A historical diagnostic projection is not live
// safety, heater, fan, GPIO or physical indicator evidence.
enum class MockHistoryIndicator : std::uint8_t { unknown, historical, timed_history };
enum class MockIndicatorDelivery : std::uint8_t { unavailable, delivered_mock };
struct MockIndicatorPort {
    void* context{};
    bool (*present)(void*,MockHistoryIndicator) noexcept{};
};
// Serialized fixture; the sink must outlive the consumer.
// No output capability, persistent state or implicit retry.
class MockLocalIndicator final {
    MockIndicatorPort sink_;
public:
    explicit MockLocalIndicator(MockIndicatorPort sink) noexcept:sink_(sink){}
    MockLocalIndicator(MockLocalIndicator const&)=delete;
    MockLocalIndicator& operator=(MockLocalIndicator const&)=delete;
    [[nodiscard]] MockIndicatorDelivery present(DiagnosticSnapshot const& snapshot) noexcept {
        if(!sink_.context || !sink_.present) return MockIndicatorDelivery::unavailable;
        // Validate the entire bounded history with the actual local UI owner.
        auto const display=MockLocalUi::project(snapshot);
        auto value=MockHistoryIndicator::unknown;
        switch(display.status){
        case LocalDisplayStatus::historical: value=MockHistoryIndicator::historical;break;
        case LocalDisplayStatus::timed_history: value=MockHistoryIndicator::timed_history;break;
        default: break;
        }
        // Explicit unknown clears a previous history indication in a willing sink.
        // A rejected delivery is not proof that a previous indication was cleared.
        return sink_.present(sink_.context,value)?MockIndicatorDelivery::delivered_mock:
            MockIndicatorDelivery::unavailable;
    }
};
}
