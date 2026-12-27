#pragma once
#include "thm/api_credentials.hpp"
namespace thm::qualification {
// Verification-only dependency candidate. Not an application grant provider.
// No algorithm fallback or caller-supplied ready flag.
class SodiumVerifier final {
    bool const ready_;
public:
    SodiumVerifier() noexcept;
    SodiumVerifier(SodiumVerifier const&)=delete;
    SodiumVerifier& operator=(SodiumVerifier const&)=delete;
    [[nodiscard]] bool ready() const noexcept{return ready_;}
    [[nodiscard]] bool verify(candidate::AuthKey const&,std::span<std::uint8_t const>,candidate::AuthSignature const&) const noexcept;
    [[nodiscard]] bool verify_proof(candidate::ApiCredential const&,candidate::SignedApiProof const&) const noexcept;
};
}
