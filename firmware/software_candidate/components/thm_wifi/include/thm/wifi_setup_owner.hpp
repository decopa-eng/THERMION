#pragma once
#include "thm/wifi_setup.hpp"
namespace thm::candidate {
// Single serialized provisioning transaction. Unknown cleanup/commit locks
// this instance. Never claims real association, connectivity or secret storage.
class WifiSetupOwner final {
    WifiSetupBackend backend_;
    WifiSetupApproval approval_;
    NetworkStatusPort network_;
    NetworkTick const ttl_;
    std::optional<NetworkTick> last_now_{};
    std::optional<WifiSetupRequest> active_{};
    std::optional<WifiProfileRecord> previous_{};
    std::optional<WifiProfileRecord> watermark_{};
    std::uint64_t sequence_{},prior_link_{};
    bool terminal_{};
    [[nodiscard]] WifiSetupResult abort() noexcept;
    [[nodiscard]] bool clock(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] bool approved(WifiSetupAction,WifiSetupRequest const&,NetworkTick) noexcept;
public:
    WifiSetupOwner(WifiSetupBackend b,WifiSetupApproval a,NetworkStatusPort n,NetworkTick ttl) noexcept:backend_(b),approval_(a),network_(n),ttl_(ttl){}
    WifiSetupOwner(WifiSetupOwner const&)=delete;
    WifiSetupOwner& operator=(WifiSetupOwner const&)=delete;
    [[nodiscard]] WifiSetupResult start(WifiSetupRequest const&,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] WifiSetupResult confirm(std::uint64_t,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] WifiSetupResult cancel(std::uint64_t,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] WifiSetupResult poll(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] WifiSetupPort port() & noexcept;
    WifiSetupPort port() &&=delete;
};
}
