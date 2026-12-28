#pragma once
#include "sdk_boot_observation.hpp"
#include "thm/signed_image_verifier.hpp"
namespace thm::qualification {
// Untrusted stored manifest/signature; no firmware bytes or SDK digest
// substitution. The boot observer independently reads the signed length
// from the actual running partition before publishing the evidence.
struct InstalledManifest {
    candidate::SignedImageManifest manifest{};
    candidate::ImageSignature signature{};
};
enum class ManifestCommit : std::uint8_t { refused, committed, unknown };
struct InstalledManifestSource {
    void* context{};
    std::optional<InstalledManifest> (*read)(void*,candidate::BootSlot) noexcept{};
};
// Separate trusted runtime witness. Must establish actual boot generation,
// security, health and rollback eligibility for this exact measured slot,
// manifest identity and original tick. A valid signature alone is not
// secure boot, application health, or a persistent boot generation.
struct BootRuntimeWitness {
    void* context{};
    std::optional<candidate::BootEvidence> (*read)(void*,BootPartitionObservation const&,
        candidate::CandidateImage const&) noexcept{};
};
class SignedBootAttestation final {
    const candidate::ImageTrustPolicy policy_;
    const InstalledManifestSource manifests_;
    const BootRuntimeWitness runtime_;
    bool busy_{};
    [[nodiscard]] std::optional<BootAttestation> read(BootPartitionObservation const& m) noexcept {
        using namespace candidate;
        if(busy_||!manifests_.context||!manifests_.read||!runtime_.context||!runtime_.read||
           !known_digest(policy_.trusted_key)||!policy_.product||!policy_.layout||
           !policy_.minimum_security_version||!policy_.maximum_image_bytes||
           m.layout!=policy_.layout||!known_slot(m.slot)||!known_digest(m.sdk_digest)||!m.capacity)return {};
        struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}} guard(busy_);
        const auto stored=manifests_.read(manifests_.context,m.slot);
        if(!stored)return {};
        auto const& manifest=stored->manifest;
        auto const& image=manifest.image;
        auto const& rollback=manifest.rollback;
        if(manifest.product!=policy_.product||manifest.security_version<policy_.minimum_security_version||
           image.layout!=policy_.layout||image.target!=m.slot||!image.bytes||
           image.bytes>policy_.maximum_image_bytes||image.bytes>m.capacity||
           !known_digest(image.digest)||!known_slot(rollback.slot)||rollback.slot==image.target||
           !rollback.generation||!known_digest(rollback.digest)||rollback.digest==image.digest)return {};
        const auto encoded=encode_manifest(manifest);
        if(sodium_init()<0||crypto_sign_verify_detached(stored->signature.data(),encoded.data(),
            encoded.size(),policy_.trusted_key.data())!=0)return {};
        const auto live=runtime_.read(runtime_.context,m,image);
        if(!live||live->running.slot!=m.slot||live->running.digest!=image.digest||
           live->running.generation<=rollback.generation||live->observed_at!=m.observed_at)return {};
        // Reuse the existing exact observation/SDK state validation;
        // no health/security promotion by this adapter.
        BootAttestation grant{m,*live,image.bytes};
        return bind_boot_observation(m,{&grant,[](void* p,BootPartitionObservation const&) noexcept{
            return std::optional{*static_cast<BootAttestation*>(p)};
        }});
    }
public:
    SignedBootAttestation(candidate::ImageTrustPolicy policy,InstalledManifestSource manifests,
        BootRuntimeWitness runtime) noexcept:policy_(policy),manifests_(manifests),runtime_(runtime){}
    SignedBootAttestation(SignedBootAttestation const&)=delete;
    SignedBootAttestation& operator=(SignedBootAttestation const&)=delete;
    [[nodiscard]] BootAttestationPort port() & noexcept {
        return {this,[](void* p,BootPartitionObservation const& m) noexcept{
            return static_cast<SignedBootAttestation*>(p)->read(m);
        }};
    }
    BootAttestationPort port() &&=delete;
};
}
