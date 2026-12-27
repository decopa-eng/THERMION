#pragma once
#include "thm/native_api_contract.hpp"
#include "thm/mock_modes.hpp"
namespace thm::candidate {
// Capture is performed by the local control composition, not by the API.
// Reads never drive modes or refresh the captured timestamp.
class ApiModeStatusOwner final {
    thm::MockModes& modes_;
    NetworkTick const age_;
    std::optional<NetworkTick> last_now_{};
    std::optional<ModeStatusSnapshot> snapshot_{};
    bool terminal_{};
    [[nodiscard]] bool clock(std::optional<NetworkTick>) noexcept;
public:
    ApiModeStatusOwner(thm::MockModes& m,NetworkTick age) noexcept:modes_(m),age_(age){}
    ApiModeStatusOwner(ApiModeStatusOwner const&)=delete;
    ApiModeStatusOwner& operator=(ApiModeStatusOwner const&)=delete;
    [[nodiscard]] bool capture(thm::ModeEvidence const&) noexcept;
    [[nodiscard]] std::optional<ModeStatusSnapshot> read(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] ApiStatusPort port() & noexcept;
    ApiStatusPort port() &&=delete;
};
}
