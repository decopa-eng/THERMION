#pragma once
#include "thm/wifi_setup.hpp"
namespace thm::candidate {
// Local provisioning consumer, cannot read or change backend storage directly.
class WifiSetupClient final {
    WifiSetupPort setup_;
public:
    explicit WifiSetupClient(WifiSetupPort p) noexcept:setup_(p){}
    [[nodiscard]] WifiSetupResult start(WifiSetupRequest const&,std::optional<NetworkTick>) const noexcept;
    [[nodiscard]] WifiSetupResult confirm(std::uint64_t,std::optional<NetworkTick>) const noexcept;
    [[nodiscard]] WifiSetupResult cancel(std::uint64_t,std::optional<NetworkTick>) const noexcept;
    [[nodiscard]] WifiSetupResult poll(std::optional<NetworkTick>) const noexcept;
};
}
