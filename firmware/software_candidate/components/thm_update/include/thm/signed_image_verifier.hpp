#pragma once
#include "thm/update_request.hpp"
#include <span>
namespace thm::candidate {
using ImagePublicKey=std::array<std::uint8_t,32>;
using ImageSignature=std::array<std::uint8_t,64>;
struct SignedImageManifest {
    std::uint64_t product{},security_version{};
    CandidateImage image{};
    BootIdentity rollback{};
};
using ManifestBytes=std::array<std::uint8_t,122>;
// Domain-separated V1, fixed width, unsigned big endian, no native padding.
[[nodiscard]] constexpr ManifestBytes encode_manifest(SignedImageManifest const& m) noexcept {
    ManifestBytes result{};std::size_t i{};
    constexpr std::array<std::uint8_t,16> domain{'T','H','E','R','M','I','O','N','-','I','M','G','-','V','1',0};
    auto bytes=[&](auto const& v){for(auto b:v)result[i++]=b;};
    auto u64=[&](std::uint64_t v){for(unsigned shift=64;shift;){shift-=8;result[i++]=static_cast<std::uint8_t>(v>>shift);}};
    bytes(domain);u64(m.product);u64(m.security_version);bytes(m.image.digest);
    u64(m.image.bytes);result[i++]=static_cast<std::uint8_t>(m.image.target);u64(m.image.layout);
    u64(m.rollback.generation);result[i++]=static_cast<std::uint8_t>(m.rollback.slot);bytes(m.rollback.digest);
    return result;
}
struct ImageTrustPolicy {
    ImagePublicKey trusted_key{};
    std::uint64_t product{},layout{},minimum_security_version{},maximum_image_bytes{};
};
struct SignedImageView {
    SignedImageManifest manifest{};
    ImageSignature signature{};
    std::span<std::uint8_t const> bytes{};
};
struct SignedImageSource {
    void* context{};
    std::optional<SignedImageView> (*read)(void*) noexcept{};
};
// Native OpenSSL provider; source bytes must stay immutable for the entire
// synchronous read/verification. No retained span, cached pass, flash access,
// device key provisioning or target crypto backend. Local maintenance intent
// is checked separately by the existing update service.
class SignedImageVerifier final {
    ImageTrustPolicy const policy_;
    SignedImageSource source_;
    std::optional<Tick> last_now_{};
    bool terminal_{};
public:
    SignedImageVerifier(ImageTrustPolicy policy,SignedImageSource source) noexcept:policy_(policy),source_(source){}
    SignedImageVerifier(SignedImageVerifier const&)=delete;
    SignedImageVerifier& operator=(SignedImageVerifier const&)=delete;
    [[nodiscard]] std::optional<VerifiedTransfer> current(std::optional<Tick>) noexcept;
    [[nodiscard]] TransferVerificationPort port() & noexcept;
    TransferVerificationPort port() &&=delete;
};
}
