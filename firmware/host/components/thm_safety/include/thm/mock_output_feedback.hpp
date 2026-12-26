#pragma once
#include "thm/output_status_contracts.hpp"
namespace thm {
// Gate history cannot establish a measured actuator state. No conversion
// from software denial to satisfied physical consistency is allowed.
[[nodiscard]] inline MockEvidence mock_output_physical_feedback(MockOutputStatusPort port) noexcept {
    auto const history=read_mock_output_history(port);
    return history?history->physical_feedback():MockEvidence::unknown;
}
}
