#pragma once
#include "thm/api_credentials.hpp"
namespace thm::qualification {
// Public-only signed configuration. Scope is a separately provisioned,
// deployment-specific identifier. No private key, storage or enrollment UI.
struct PeerProvision {
    candidate::ApiCredential credential{};
    candidate::AuthKey server_pin{};
    constexpr bool operator==(PeerProvision const&) const noexcept=default;
};
using ProvisionBytes=std::array<std::uint8_t,187>;
[[nodiscard]] ProvisionBytes encode_peer_provision(candidate::AuthKey const& scope,PeerProvision const&) noexcept;
// Serialized volatile trust boundary. Root and scope are out-of-band trust
// inputs. No claim of secure storage, hardware identity or restart replay protection.
class PeerProvisionOwner final {
    candidate::AuthKey root_,scope_;
    std::uint64_t generation_{};
    std::optional<PeerProvision> active_{};
    std::optional<candidate::NetworkTick> last_{};
    bool retired_{};
    [[nodiscard]] bool observe(std::optional<candidate::NetworkTick>) noexcept;
public:
    PeerProvisionOwner(candidate::AuthKey root,candidate::AuthKey scope) noexcept;
    PeerProvisionOwner(PeerProvisionOwner const&)=delete;
    PeerProvisionOwner& operator=(PeerProvisionOwner const&)=delete;
    [[nodiscard]] bool install(PeerProvision,candidate::AuthSignature,std::uint64_t expected,
        std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    [[nodiscard]] bool revoke(std::uint64_t expected,std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    [[nodiscard]] std::optional<PeerProvision> current() const noexcept{return active_;}
    [[nodiscard]] candidate::CredentialPort port() const & noexcept;
    candidate::CredentialPort port() const &&=delete;
};
}
