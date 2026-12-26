#pragma once
#include "thm/mock_output_gate.hpp"
#include "thm/output_request_contracts.hpp"
#include "thm/output_status_contracts.hpp"
namespace thm {
// Serialized adapter records only operations forwarded through this instance.
// Gate must outlive it; direct calls to the gate are not observed here.
// No timestamp or measured physical feedback is synthesized.
class MockOutputStatusWitness final {
    MockOutputGate& gate_;
    std::optional<MockOutputHistory> last_{};
public:
    explicit MockOutputStatusWitness(MockOutputGate& gate) noexcept:gate_(gate){}
    MockOutputStatusWitness(MockOutputStatusWitness const&)=delete;
    MockOutputStatusWitness& operator=(MockOutputStatusWitness const&)=delete;
    [[nodiscard]] MockGateResult submit(MockGateRequest const& request) noexcept {
        auto const result=gate_.submit(request);
        last_=MockOutputHistory{MockOutputOperation::request,request,result};
        return result;
    }
    [[nodiscard]] MockGateResult observe() noexcept {
        auto const result=gate_.observe();
        last_=MockOutputHistory{MockOutputOperation::observation,std::nullopt,result};
        return result;
    }
    [[nodiscard]] MockOutputRequestPort request_port() & noexcept {
        return {this,[](void* p,MockGateRequest const& request) noexcept {
            return static_cast<MockOutputStatusWitness*>(p)->submit(request);
        }};
    }
    MockOutputRequestPort request_port() &&=delete;
    [[nodiscard]] MockOutputStatusPort status_port() const& noexcept {
        return {this,[](void const* p) noexcept {
            return static_cast<MockOutputStatusWitness const*>(p)->last_;
        }};
    }
    MockOutputStatusPort status_port() const&&=delete;
};
}
