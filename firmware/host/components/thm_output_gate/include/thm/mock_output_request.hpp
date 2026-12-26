#pragma once
#include "thm/mock_output_gate.hpp"
#include "thm/output_request_contracts.hpp"
namespace thm {
// Gate owner must outlive the serialized port. No direct context or output
// access exposed to the runtime. Every forwarded request reaches the gate.
[[nodiscard]] inline MockOutputRequestPort output_request_port(MockOutputGate& gate) noexcept {
    return {&gate,[](void* p,MockGateRequest const& request) noexcept {
        return static_cast<MockOutputGate*>(p)->submit(request);
    }};
}
MockOutputRequestPort output_request_port(MockOutputGate&&)=delete;
}
