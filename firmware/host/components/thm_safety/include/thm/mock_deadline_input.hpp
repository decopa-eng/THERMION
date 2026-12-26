#pragma once
#include "thm/deadline_health_contracts.hpp"
#include "thm/mock_safety.hpp"
namespace thm {
// Bounded input adapter: only internally consistent, same-tick timely
// synthetic evidence can satisfy the mock deadline field. No permit.
[[nodiscard]] inline MockEvidence mock_deadline_evidence(
    MockDeadlineObservation const& evidence,std::optional<Tick> now) noexcept {
    if(!now || !evidence.evaluated_at || *now!=*evidence.evaluated_at ||
       evidence.exclusive_deadline==0)return MockEvidence::unknown;
    switch(evidence.status){
    case MockDeadlineStatus::timely:
        if(evidence.completed_at && *evidence.completed_at<=*now &&
           *now<evidence.exclusive_deadline)return MockEvidence::satisfied;
        return MockEvidence::unknown;
    case MockDeadlineStatus::late:
        if(!evidence.completed_at && *now>=evidence.exclusive_deadline)return MockEvidence::failed;
        return MockEvidence::unknown;
    default:return MockEvidence::unknown;
    }
}
[[nodiscard]] inline MockSafetyDecision evaluate_with_mock_deadline(
    MockSafety& safety,MockSafetyInput input,MockDeadlinePort provider) noexcept {
    // Read current provider state at evaluation, not a caller-supplied cache.
    input.deadline=mock_deadline_evidence(provider.current(),input.now);
    return safety.evaluate(input);
}
}
