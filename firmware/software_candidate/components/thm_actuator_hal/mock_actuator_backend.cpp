#include "thm/mock_actuator_backend.hpp"
#include <limits>
namespace thm::candidate {
MockGateResult MockActuatorBackend::deny(MockGateResult result,bool request) noexcept {
    auto& counter=request?audit_.requests:audit_.observations;
    if(counter!=std::numeric_limits<std::uint64_t>::max())++counter;
    audit_.last_reason=result.reason;
    return result;
}
}
