#pragma once
#include "thm/native_api_contract.hpp"
#include "thm/mock_modes.hpp"
namespace thm::candidate {
// Only STOP is remotely available; no start, setpoint, reset or rearm.
class RemoteStopOwner final {
    thm::MockModes& modes_;
    NetworkStatusPort network_;
    ApiGrantPort grants_;
    NetworkTick const ttl_;
    std::optional<NetworkTick> last_now_{};
    bool terminal_{};
public:
    RemoteStopOwner(thm::MockModes& m,NetworkStatusPort n,ApiGrantPort g,NetworkTick ttl) noexcept:modes_(m),network_(n),grants_(g),ttl_(ttl){}
    RemoteStopOwner(RemoteStopOwner const&)=delete;
    RemoteStopOwner& operator=(RemoteStopOwner const&)=delete;
    [[nodiscard]] bool submit(ApiRequest const&,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] RemoteStopPort port() & noexcept;
    RemoteStopPort port() &&=delete;
};
}
