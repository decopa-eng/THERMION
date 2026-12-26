#pragma once
#include "thm/mode_status_contracts.hpp"
namespace thm {
// Passive structural projection, exactly one read; never interpret the
// stored expiry as current validity. No callbacks into control logic.
class MockModeStatusReader final {
    MockModeStatusPort port_;
public:
    explicit MockModeStatusReader(MockModeStatusPort port) noexcept:port_(port){}
    [[nodiscard]] std::optional<MockModeStatus> observe() const noexcept {
        auto const v=port_.current();
        if(!v||v->generation==0)return {};
        switch(v->intent){
        case MockIntent::stopped:
            if(v->expires_at)return {};
            break;
        case MockIntent::manual_heat:case MockIntent::local_auto:
        case MockIntent::user_fan:case MockIntent::drying:
            if(!v->ready||v->terminal||!v->expires_at||*v->expires_at==0)return {};
            break;
        default:return {};
        }
        if(v->terminal&&v->ready)return {};
        return MockModeStatus{v->intent,v->generation,v->ready,v->terminal,
                              v->stop_asserted(),v->expires_at,std::nullopt};
    }
};
}
