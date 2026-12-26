#pragma once
#include "thm/runtime.hpp"
#include "thm/output_request_contracts.hpp"
namespace thm {
enum class MockDispatchStatus : std::uint8_t { not_running, forwarded_denied };
struct MockDispatchResult {
    MockDispatchStatus status{MockDispatchStatus::not_running};
    std::optional<MockGateResult> gate{};
    [[nodiscard]] constexpr bool applied() const noexcept {return false;}
};
// Serialized host-only request dispatch. Lifecycle check is an additional
// refusal condition, not a permit. This does not replace gate observation
// at STOP/authority loss; no claim of retiring an unobserved authority.
[[nodiscard]] inline MockDispatchResult dispatch_mock_output(
    Runtime const& runtime,MockOutputRequestPort port,MockGateRequest const& request) noexcept {
    if(runtime.state()!=Lifecycle::running)return {};
    return {MockDispatchStatus::forwarded_denied,port.send(request)};
}
}
