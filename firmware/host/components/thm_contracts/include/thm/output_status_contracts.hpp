#pragma once
#include "thm/gate_contracts.hpp"
namespace thm {
// Last completed host gate operation, not a current command, live physical
// feedback or evidence that a physical output is off.
enum class MockOutputOperation : std::uint8_t { request, observation };
struct MockOutputHistory {
    MockOutputOperation operation{};
    std::optional<MockGateRequest> request{};
    MockGateResult result{};
    [[nodiscard]] constexpr std::optional<bool> physical_effect() const noexcept {return std::nullopt;}
    [[nodiscard]] constexpr MockEvidence physical_feedback() const noexcept {return MockEvidence::unknown;}
};
struct MockOutputStatusPort {
    void const* context{};
    std::optional<MockOutputHistory> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<MockOutputHistory> current() const noexcept {
        return context&&read?read(context):std::nullopt;
    }
};
[[nodiscard]] constexpr bool valid_mock_output_history(MockOutputHistory const& h) noexcept {
    switch(h.operation){
    case MockOutputOperation::request:if(!h.request)return false;break;
    case MockOutputOperation::observation:if(h.request)return false;break;
    default:return false;
    }
    switch(h.result.reason){
    case MockGateReason::no_permit:case MockGateReason::clock_invalid:
    case MockGateReason::context_unavailable:case MockGateReason::context_invalid:
    case MockGateReason::context_regressed:case MockGateReason::stop_asserted:
    case MockGateReason::safety_fault:case MockGateReason::feedback_invalid:
    case MockGateReason::retired_authority:return true;
    case MockGateReason::retired_identity:case MockGateReason::malformed_request:
    case MockGateReason::expired_request:case MockGateReason::replay:
        return h.operation==MockOutputOperation::request;
    }
    return false;
}
[[nodiscard]] inline std::optional<MockOutputHistory> read_mock_output_history(MockOutputStatusPort p) noexcept {
    auto const h=p.current();
    return h&&valid_mock_output_history(*h)?h:std::nullopt;
}
}
