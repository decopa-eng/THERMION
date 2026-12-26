#pragma once
#include "thm/mock_regulation.hpp"
#include "thm/regulation_request_contracts.hpp"
namespace thm {
// Borrowed serialized provider. Calls actual boundary once; a nonzero
// numeric coordinate or integral cannot cross this request interface.
[[nodiscard]] inline MockRegulationRequestPort regulation_request_port(MockRegulationBoundary& owner) noexcept {
    return {&owner,[](void* p,NumericSnapshotInput const& in) noexcept -> std::optional<MockRegulationRequest>{
        auto const result=static_cast<MockRegulationBoundary*>(p)->evaluate(in);
        if(result.numeric.bounded_coordinate!=0||result.numeric.integral!=0)return {};
        MockRegulationRequest out{in.now,in.config_generation,in.mode.generation,result.status,result.numeric.status};
        return valid_mock_regulation_disposition(out)?std::optional{out}:std::nullopt;
    }};
}
MockRegulationRequestPort regulation_request_port(MockRegulationBoundary&&)=delete;
}
