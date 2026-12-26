#pragma once
#include "thm/mock_safety.hpp"
#include "thm/fault_reset_request_contracts.hpp"
namespace thm {
// Borrowed serialized safety owner and input source. No durable clear,
// mode callback or output capability. All participants must outlive adapter.
class MockFaultResetEndpoint final {
    MockSafety& safety_;
    ClockPort clock_;
    MockFaultResetInputPort input_;
    [[nodiscard]] MockAcknowledge evaluate(MockFaultResetRequest const& r,Tick evaluated_at) noexcept {
        auto const now=clock_.now();
        if(now!=evaluated_at||!valid_mock_fault_reset(r,now))return MockAcknowledge::refused;
        auto const in=input_.current(*now);
        auto const after=clock_.now();
        if(!after||after!=now||!in||in->now!=now||!in->stop_asserted||
           in->authority_generation!=r.generation||in->config_generation!=r.config)
            return MockAcknowledge::refused;
        return safety_.acknowledge(*in,r.incident);
    }
public:
    MockFaultResetEndpoint(MockSafety& safety,ClockPort clock,MockFaultResetInputPort input) noexcept
        :safety_(safety),clock_(clock),input_(input){}
    MockFaultResetEndpoint(MockFaultResetEndpoint const&)=delete;
    MockFaultResetEndpoint& operator=(MockFaultResetEndpoint const&)=delete;
    [[nodiscard]] MockFaultResetPort port() & noexcept {
        return {this,[](void* p,MockFaultResetRequest const& r,Tick evaluated_at) noexcept {
            return static_cast<MockFaultResetEndpoint*>(p)->evaluate(r,evaluated_at);
        }};
    }
    MockFaultResetPort port() &&=delete;
};
}
