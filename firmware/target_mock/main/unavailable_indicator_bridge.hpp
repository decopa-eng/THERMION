#pragma once
#include "thm/mock_local_indicator.hpp"
#include "thm/target_indicator_contracts.hpp"
namespace thm {
// Composition-only adapter: HAL does not depend on the local UI component.
// Serialized and borrowed. No target delivery or state change is asserted.
class UnavailableIndicatorBridge final {
    MockTargetIndicatorPort port_;
public:
    explicit UnavailableIndicatorBridge(MockTargetIndicatorPort port) noexcept:port_(port){}
    UnavailableIndicatorBridge(UnavailableIndicatorBridge const&)=delete;
    UnavailableIndicatorBridge& operator=(UnavailableIndicatorBridge const&)=delete;
    [[nodiscard]] MockIndicatorPort port() & noexcept {
        return {this,[](void* p,MockHistoryIndicator kind) noexcept {
            auto const& self=*static_cast<UnavailableIndicatorBridge const*>(p);
            MockTargetHistory value{};
            switch(kind){
            case MockHistoryIndicator::unknown:value=MockTargetHistory::unknown;break;
            case MockHistoryIndicator::historical:value=MockTargetHistory::historical;break;
            case MockHistoryIndicator::timed_history:value=MockTargetHistory::timed_history;break;
            default:return false;
            }
            (void)self.port_.send(value);
            return false;
        }};
    }
    MockIndicatorPort port() &&=delete;
};
}
