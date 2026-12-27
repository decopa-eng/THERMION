#pragma once
#include "thm/network_status.hpp"
namespace thm::candidate {
// API transport identity only; does not authorize application requests.
class ApiNetworkView final {
    NetworkStatusPort source_;
public:
    explicit ApiNetworkView(NetworkStatusPort s) noexcept:source_(s){}
    [[nodiscard]] std::optional<NetworkIdentity> identity(std::optional<NetworkTick>) const noexcept;
};
// Provisioning can observe association, but only addressed state has a
// usable network generation. Neither state authorizes provisioning changes.
class ProvisioningNetworkView final {
    NetworkStatusPort source_;
public:
    explicit ProvisioningNetworkView(NetworkStatusPort s) noexcept:source_(s){}
    [[nodiscard]] bool associated(std::optional<NetworkTick>) const noexcept;
};
class DiagnosticsNetworkView final {
    NetworkStatusPort source_;
public:
    explicit DiagnosticsNetworkView(NetworkStatusPort s) noexcept:source_(s){}
    [[nodiscard]] std::optional<NetworkStatus> observe(std::optional<NetworkTick>) const noexcept;
};
}
