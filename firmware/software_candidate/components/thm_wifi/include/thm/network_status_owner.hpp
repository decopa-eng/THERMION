#pragma once
#include "thm/network_status.hpp"
namespace thm::candidate {
// Serialized native Wi-Fi event owner. New link generation required after
// disconnect, expiry, or malformed current-link evidence. Address generation
// increases on IP replacement; old address identities cannot be restored.
class NetworkStatusOwner final {
    NetworkTick const maximum_age_;
    std::optional<NetworkTick> last_now_{};
    std::optional<NetworkEvent> current_{};
    std::uint64_t link_{},address_{},sequence_{};
    bool retired_{true},terminal_{};
    [[nodiscard]] bool clock(std::optional<NetworkTick>) noexcept;
    void retire() noexcept {current_.reset();retired_=true;}
public:
    explicit NetworkStatusOwner(NetworkTick maximum_age) noexcept:maximum_age_(maximum_age),terminal_(!maximum_age){}
    NetworkStatusOwner(NetworkStatusOwner const&)=delete;
    NetworkStatusOwner& operator=(NetworkStatusOwner const&)=delete;
    [[nodiscard]] bool submit(NetworkEvent,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] std::optional<NetworkStatus> current(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] NetworkStatusPort port() & noexcept;
    NetworkStatusPort port() &&=delete;
};
}
