#include "sodium_verifier.hpp"
#include <sodium.h>
namespace thm::qualification {
static_assert(crypto_sign_PUBLICKEYBYTES==32&&crypto_sign_BYTES==64);
SodiumVerifier::SodiumVerifier() noexcept:ready_(sodium_init()>=0){}
bool SodiumVerifier::verify(candidate::AuthKey const& key,std::span<std::uint8_t const> message,
    candidate::AuthSignature const& signature) const noexcept {
    if(!ready_||!candidate::nonzero_auth_bytes(key))return false;
    // Empty RFC vector has a non-null pointer even when the span is empty.
    constexpr std::uint8_t empty{};
    return crypto_sign_verify_detached(signature.data(),message.empty()?&empty:message.data(),
        static_cast<unsigned long long>(message.size()),key.data())==0;
}
bool SodiumVerifier::verify_proof(candidate::ApiCredential const& cred,candidate::SignedApiProof const& proof) const noexcept {
    if(!cred.generation||cred.generation!=proof.generation||cred.epoch!=proof.epoch||
       !candidate::nonzero_auth_bytes(cred.epoch))return false;
    auto bytes=candidate::encode_auth(proof);
    return verify(cred.key,bytes,proof.signature);
}
}
