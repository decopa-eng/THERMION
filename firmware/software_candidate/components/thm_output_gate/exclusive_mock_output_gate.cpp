#include "thm/exclusive_mock_output_gate.hpp"
namespace thm::candidate {
MockGateResult ExclusiveMockOutputGate::evaluate(MockGateRequest const* request) noexcept {
    // No nested backend operation or synthetic acknowledgement on reentry.
    if(busy_)return {MockGateReason::context_invalid};
    busy_=true;
    auto result=request?gate_.submit(*request):gate_.observe();
    result=backend_.deny(result,request!=nullptr);
    busy_=false;
    return result;
}
MockGateResult ExclusiveMockOutputGate::submit(MockGateRequest const& request) noexcept{return evaluate(&request);}
MockGateResult ExclusiveMockOutputGate::observe() noexcept{return evaluate(nullptr);}
}
