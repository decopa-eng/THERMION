#pragma once
#include "thm/runtime_health_contracts.hpp"
namespace thm {
// Passive diagnostic read, exactly one provider read and no cached fallback.
// No control callback, liveness assertion or inference of absent loss as zero.
class MockRuntimeHealthReader final {
    MockRuntimeHealthPort port_;
public:
    explicit MockRuntimeHealthReader(MockRuntimeHealthPort p) noexcept:port_(p){}
    [[nodiscard]] std::optional<MockRuntimeHealth> observe() const noexcept {
        auto const v=port_.current();
        if(!v)return {};
        switch(v->state){
        case Lifecycle::constructed:case Lifecycle::initialized:case Lifecycle::ready:
            if(v->completed_steps!=0)return {};
            break;
        case Lifecycle::running:case Lifecycle::quiescing:case Lifecycle::stopped:case Lifecycle::faulted:
            break;
        default:return {};
        }
        return v;
    }
};
}
