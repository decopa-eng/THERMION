#pragma once
#include "thm/api_credentials.hpp"
#include <limits>
namespace thm::candidate {
// One public verification key, no private keys or passwords. Volatile native
// store; local approval and a fresh externally generated epoch are prerequisites.
class ApiCredentialOwner final {
    std::uint64_t generation_{};
    std::optional<ApiCredential> record_{};
public:
    ApiCredentialOwner()=default;
    ApiCredentialOwner(ApiCredentialOwner const&)=delete;
    ApiCredentialOwner& operator=(ApiCredentialOwner const&)=delete;
    [[nodiscard]] bool install(ApiCredential c,std::uint64_t expected,bool local) noexcept {
        if(!local||expected!=generation_||generation_==std::numeric_limits<std::uint64_t>::max()||c.generation!=generation_+1||
           !nonzero_auth_bytes(c.key)||!nonzero_auth_bytes(c.epoch)||!c.network.link||!c.network.address||!c.session||!c.expiry||
           !supports(SessionConsumer::api,c.lane)||(!c.status&&!c.stop))return false;
        generation_=c.generation;record_=c;return true;
    }
    [[nodiscard]] bool revoke(std::uint64_t expected,bool local) noexcept {
        if(!local||expected!=generation_)return false;
        record_.reset(); // never wrap generation; exhausted store stays revoked
        if(generation_!=std::numeric_limits<std::uint64_t>::max())++generation_;
        return true;
    }
    [[nodiscard]] CredentialPort port() const & noexcept {
        return {this,[](void const* p) noexcept{return static_cast<ApiCredentialOwner const*>(p)->record_;}};
    }
    CredentialPort port() const &&=delete;
};
}
