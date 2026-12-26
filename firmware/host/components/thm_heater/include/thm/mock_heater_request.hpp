#pragma once
#include "thm/mock_sampled_heater.hpp"
#include "thm/heater_request_contracts.hpp"
namespace thm {
// Borrowed serialized policy and sample source; owners outlive adapter.
// Actual sampled policy is evaluated once. No hardware or physical authority.
class MockHeaterRequestEndpoint final {
    MockHeater const& heater_;
    MockPolicySamplePort samples_;
    MockSensorConfig const config_;
public:
    MockHeaterRequestEndpoint(MockHeater const& heater,MockPolicySamplePort samples,
                              MockSensorConfig config) noexcept
        :heater_(heater),samples_(samples),config_(config){}
    MockHeaterRequestEndpoint(MockHeater const&&,MockPolicySamplePort,MockSensorConfig)=delete;
    MockHeaterRequestEndpoint(MockHeaterRequestEndpoint const&)=delete;
    MockHeaterRequestEndpoint& operator=(MockHeaterRequestEndpoint const&)=delete;
    [[nodiscard]] MockHeaterRequestPort port() & noexcept {
        return {this,[](void* p,ThermalMockContext const& c) noexcept -> std::optional<MockHeaterRequest>{
            auto& self=*static_cast<MockHeaterRequestEndpoint*>(p);
            MockHeaterRequest out{c.now,c.identity,evaluate_sampled_heater(self.heater_,c,self.samples_,self.config_)};
            return valid_mock_heater_request(out,c)?std::optional{out}:std::nullopt;
        }};
    }
    MockHeaterRequestPort port() &&=delete;
};
}
