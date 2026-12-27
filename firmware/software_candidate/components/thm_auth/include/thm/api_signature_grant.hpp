#pragma once
#include "thm/api_credentials.hpp"
namespace thm::candidate {
// Synchronous, serialized native verifier. Proof source supplies signature
// bytes, not authority. One owner per store; replay watermark is volatile.
class ApiSignatureGrant final {
    CredentialPort credentials_;
    ApiProofSource proof_;
    NetworkStatusPort network_;
    NetworkTick const ttl_;
    std::optional<NetworkTick> last_now_{};
    std::uint64_t generation_{},last_operation_{};
    bool terminal_{};
public:
    ApiSignatureGrant(CredentialPort c,ApiProofSource p,NetworkStatusPort n,NetworkTick ttl) noexcept:credentials_(c),proof_(p),network_(n),ttl_(ttl){}
    ApiSignatureGrant(ApiSignatureGrant const&)=delete;
    ApiSignatureGrant& operator=(ApiSignatureGrant const&)=delete;
    [[nodiscard]] bool authorize(ApiRequest const&,NetworkTick) noexcept;
    [[nodiscard]] ApiGrantPort port() & noexcept;
    ApiGrantPort port() &&=delete;
};
}
