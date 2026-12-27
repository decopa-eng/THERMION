#include "thm/signed_image_verifier.hpp"
#include <openssl/evp.h>
#include <openssl/crypto.h>
#include <memory>
namespace thm::candidate {
namespace {
using Key=std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)>;
using Context=std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)>;
[[nodiscard]] bool verify_signature(ImagePublicKey const& key,ManifestBytes const& data,ImageSignature const& sig) noexcept {
    Key p(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519,nullptr,key.data(),key.size()),EVP_PKEY_free);
    Context ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    return p&&ctx&&EVP_DigestVerifyInit(ctx.get(),nullptr,nullptr,nullptr,p.get())==1&&
        EVP_DigestVerify(ctx.get(),sig.data(),sig.size(),data.data(),data.size())==1;
}
[[nodiscard]] bool verify_digest(std::span<std::uint8_t const> bytes,ImageDigest const& expected) noexcept {
    ImageDigest actual{};unsigned length{};
    return EVP_Digest(bytes.data(),bytes.size(),actual.data(),&length,EVP_sha256(),nullptr)==1&&
        length==actual.size()&&CRYPTO_memcmp(actual.data(),expected.data(),actual.size())==0;
}
}
std::optional<VerifiedTransfer> SignedImageVerifier::current(std::optional<Tick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){terminal_=true;return {};}
    last_now_=now;
    if(!source_.context||!source_.read||!known_digest(policy_.trusted_key)||!policy_.product||!policy_.layout||
       !policy_.minimum_security_version||!policy_.maximum_image_bytes)return {};
    auto v=source_.read(source_.context);if(!v)return {};
    auto const& m=v->manifest;auto const& im=m.image;auto const& rb=m.rollback;
    if(m.product!=policy_.product||m.security_version<policy_.minimum_security_version||
       im.layout!=policy_.layout||!im.bytes||im.bytes>policy_.maximum_image_bytes||im.bytes!=v->bytes.size()||
       !known_slot(im.target)||!known_slot(rb.slot)||im.target==rb.slot||!rb.generation||
       !known_digest(im.digest)||!known_digest(rb.digest)||im.digest==rb.digest)return {};
    // Reject untrusted metadata before hashing potentially large image bytes.
    if(!verify_signature(policy_.trusted_key,encode_manifest(m),v->signature)||!verify_digest(v->bytes,im.digest))return {};
    return VerifiedTransfer{im,rb,*now,true,true,true};
}
TransferVerificationPort SignedImageVerifier::port() & noexcept {
    return {this,[](void* p,std::optional<Tick> now) noexcept{
        return static_cast<SignedImageVerifier*>(p)->current(now);
    }};
}
}
