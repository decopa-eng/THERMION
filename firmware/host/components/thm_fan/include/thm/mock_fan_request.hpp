#pragma once
#include "thm/mock_sampled_fan.hpp"
#include "thm/fan_request_contracts.hpp"
namespace thm {
// Borrowed serialized owners. Actual fan policy preserves separate cooling
// assessment even if the user context is missing. No physical feedback.
class MockFanRequestEndpoint final {
    MockFan const& fan_;
    MockPolicySamplePort samples_;
    MockSensorConfig const config_;
public:
    MockFanRequestEndpoint(MockFan const& fan,MockPolicySamplePort samples,
                           MockSensorConfig config) noexcept:fan_(fan),samples_(samples),config_(config){}
    MockFanRequestEndpoint(MockFan const&&,MockPolicySamplePort,MockSensorConfig)=delete;
    MockFanRequestEndpoint(MockFanRequestEndpoint const&)=delete;
    MockFanRequestEndpoint& operator=(MockFanRequestEndpoint const&)=delete;
    [[nodiscard]] MockFanRequestPort port() & noexcept {
        return {this,[](void* p,ThermalMockContext const& c,ProtectiveCoolingAssessment const& assessment,
                          Tick now) noexcept -> std::optional<MockFanRequest>{
            auto& self=*static_cast<MockFanRequestEndpoint*>(p);
            MockFanRequest r{now,c.identity,assessment.config,assessment.epoch,
                evaluate_sampled_fan(self.fan_,c,assessment,now,self.samples_,self.config_)};
            return valid_mock_fan_request(r,c,assessment,now)?std::optional{r}:std::nullopt;
        }};
    }
    MockFanRequestPort port() &&=delete;
};
}
