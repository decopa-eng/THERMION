#pragma once
#include "thm/regulation_contracts.hpp"
namespace thm {
// Bounded denial-only host request record. Deliberately no magnitude,
// physical output, actuator capability or permission field.
struct MockRegulationRequest {
    std::optional<Tick> evaluated_at{};
    std::uint64_t config{};
    std::uint64_t generation{};
    NumericBoundaryStatus disposition{NumericBoundaryStatus::invalid_context};
    NumericStatus numeric_status{NumericStatus::inhibited};
};
struct MockRegulationRequestPort {
    void* context{};
    std::optional<MockRegulationRequest> (*evaluate)(void*,NumericSnapshotInput const&) noexcept{};
    [[nodiscard]] std::optional<MockRegulationRequest> read(NumericSnapshotInput const& in) const noexcept {
        return context&&evaluate?evaluate(context,in):std::nullopt;
    }
};
[[nodiscard]] constexpr bool valid_mock_regulation_disposition(MockRegulationRequest const& r) noexcept {
    switch(r.disposition){
    case NumericBoundaryStatus::invalid_config:return r.numeric_status==NumericStatus::invalid_config||r.numeric_status==NumericStatus::inhibited;
    case NumericBoundaryStatus::invalid_context:case NumericBoundaryStatus::invalid_sample:
    case NumericBoundaryStatus::replay_or_order:case NumericBoundaryStatus::mode_ineligible:
        return r.numeric_status==NumericStatus::inhibited||r.numeric_status==NumericStatus::terminal_clock;
    case NumericBoundaryStatus::inhibited:return r.numeric_status==NumericStatus::inhibited;
    case NumericBoundaryStatus::terminal_clock:return r.numeric_status==NumericStatus::terminal_clock;
    }
    return false;
}
}
