#pragma once
#include "thm/boot_evidence_owner.hpp"
#include "ota_layout_policy.hpp"
#include <span>
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "esp_partition.h"
#endif
namespace thm::qualification {
// ESP-IDF application-image digest domain, NOT the manifest's digest of
// the complete signed transfer bytes. Never substitute one for the other.
// Actual read-only hardware state, not a configured build flag. Secure
// boot enabled is necessary, never sufficient, for verified platform trust.
struct BootHardwareState {
    bool secure_boot{},flash_encryption{};
    constexpr bool operator==(BootHardwareState const&) const noexcept=default;
};
struct BootHardwarePolicy {
    bool require_flash_encryption{};
};
struct BootPartitionObservation {
    candidate::BootSlot slot{};
    std::uint32_t address{},capacity{};
    candidate::ImageDigest sdk_digest{};
    candidate::BootValidation sdk_validation{};
    candidate::Tick observed_at{};
    // SDK rollback query concerns the OTHER bootable app, not this image.
    bool sdk_other_slot_rollback_possible{};
    std::uint64_t layout{};
    std::optional<BootHardwareState> hardware{};
    bool sdk_running_selected{},sdk_rollback_enabled{};
    constexpr bool operator==(BootPartitionObservation const&) const noexcept=default;
};
// Borrowed trusted platform authority must independently establish the
// boot generation, exact mapping between SDK image and manifest digests,
// application self-test and boot security. Merely echoing this sample or
// observing ESP_OTA_IMG_VALID is not such an authority.
struct BootAttestation {
    BootPartitionObservation measured{};
    candidate::BootEvidence evidence{};
    std::uint64_t manifest_bytes{}; // trusted exact complete-transfer length
};
struct BootAttestationPort {
    void* context{};
    std::optional<BootAttestation> (*read)(void*,BootPartitionObservation const&) noexcept{};
};
[[nodiscard]] inline std::optional<BootAttestation> bind_boot_observation(
    BootPartitionObservation const& m,BootAttestationPort authority) noexcept {
    using namespace candidate;
    if(!authority.context||!authority.read||!m.layout||!known_slot(m.slot)||!m.address||!m.capacity||
       !known_digest(m.sdk_digest)||
       (m.sdk_validation!=BootValidation::pending&&m.sdk_validation!=BootValidation::confirmed&&
        m.sdk_validation!=BootValidation::rejected))return {};
    const auto a=authority.read(authority.context,m);
    if(!a||a->measured!=m||!a->manifest_bytes||a->manifest_bytes>m.capacity)return {};
    auto const& e=a->evidence;
    if(!e.running.generation||e.running.slot!=m.slot||!known_digest(e.running.digest)||
       e.observed_at!=m.observed_at||
       (e.security!=BootSecurity::unknown&&e.security!=BootSecurity::verified&&e.security!=BootSecurity::failed)||
       (e.validation!=BootValidation::pending&&e.validation!=BootValidation::confirmed&&e.validation!=BootValidation::rejected)||
       (e.validation==BootValidation::confirmed&&m.sdk_validation!=BootValidation::confirmed)||
       (m.sdk_validation==BootValidation::rejected&&e.validation!=BootValidation::rejected)||
       (e.rollback_eligible&&(!m.sdk_running_selected||!m.sdk_rollback_enabled||
         m.sdk_validation!=BootValidation::confirmed||e.security!=BootSecurity::verified||
         e.validation!=BootValidation::confirmed)))return {};
    return a;
}
// Independently supplied boot trust must agree with real device state.
// Negative/unknown evidence stays negative/unknown; hardware flags alone
// never promote a claim. Missing/contradictory positive evidence is denied.
[[nodiscard]] constexpr bool hardware_consistent(BootPartitionObservation const& m,
    candidate::BootEvidence const& evidence,BootHardwarePolicy policy) noexcept {
    using namespace candidate;
    if(evidence.security!=BootSecurity::verified)
        return !evidence.rollback_eligible;
    return m.hardware&&m.hardware->secure_boot&&
        (!policy.require_flash_encryption||m.hardware->flash_encryption);
}
// Read-only exact byte-domain verification. The reader returns true only
// after filling the entire requested span. Fixed scratch space, no heap,
// no padding/whole-slot substitution, no retained bytes. Both callbacks
// use the same serialized owner and monotonic epoch. No SDK write access.
struct BootByteReader {
    void* context{};
    bool (*read)(void*,std::size_t,std::span<std::uint8_t>) noexcept{};
    std::optional<candidate::Tick> (*clock)(void*) noexcept{};
};
[[nodiscard]] inline bool verify_partition_bytes(std::uint64_t length,std::uint32_t capacity,
    candidate::ImageDigest const& digest,candidate::Tick observed_at,BootByteReader reader,
    candidate::Tick deadline) noexcept {
    using namespace candidate;
    if(!reader.context||!reader.read||!reader.clock||!length||
       length>capacity||!known_digest(digest)||deadline<=observed_at||sodium_init()<0)return false;
    static_assert(crypto_hash_sha256_BYTES==ImageDigest{}.size());
    crypto_hash_sha256_state hash{};
    if(crypto_hash_sha256_init(&hash)!=0)return false;
    std::array<std::uint8_t,256> buffer{};
    auto last=observed_at;
    auto timely=[&]() noexcept {
        const auto now=reader.clock(reader.context);
        if(!now||*now<last||*now>=deadline)return false;
        last=*now;return true;
    };
    const auto total=static_cast<std::size_t>(length);
    for(std::size_t offset=0;offset<total;){
        const auto count=total-offset<buffer.size()?total-offset:buffer.size();
        if(!timely()||!reader.read(reader.context,offset,std::span(buffer).first(count))||
           !timely()||crypto_hash_sha256_update(&hash,buffer.data(),count)!=0)return false;
        offset+=count;
    }
    ImageDigest actual{};
    return crypto_hash_sha256_final(&hash,actual.data())==0&&timely()&&
        sodium_memcmp(actual.data(),digest.data(),actual.size())==0;
}
[[nodiscard]] inline bool verify_boot_bytes(BootAttestation const& grant,BootByteReader reader,
    candidate::Tick deadline) noexcept {
    return verify_partition_bytes(grant.manifest_bytes,grant.measured.capacity,grant.evidence.running.digest,
        grant.measured.observed_at,reader,deadline);
}
// Combine independently attested manifest identity with the measured
// geometry. Both digest domains remain separate. This is a necessary
// preflight check, not a storage or execution grant.
[[nodiscard]] inline bool matches_update_target(OtaLayoutPolicy const& policy,OtaGeometry const& geometry,
    BootPartitionObservation const& measured,candidate::BootEvidence const& boot,
    candidate::VerifiedTransfer const& transfer,candidate::Tick maximum_age) noexcept {
    using namespace candidate;
    if(!maximum_age||!transfer.integrity||!transfer.compatibility||!transfer.authorization||
       !known_slot(measured.slot)||!known_digest(measured.sdk_digest)||
       measured.layout!=policy.id||measured.sdk_validation!=BootValidation::confirmed||
       !measured.sdk_running_selected||!measured.sdk_rollback_enabled||
       boot.validation!=BootValidation::confirmed||
       boot.security!=BootSecurity::verified||!boot.rollback_eligible||
       !boot.running.generation||!known_digest(boot.running.digest)||
       boot.running.slot!=measured.slot||boot.running!=transfer.rollback||
       boot.running.digest==transfer.image.digest||
       boot.observed_at!=measured.observed_at||transfer.observed_at>measured.observed_at||
       measured.observed_at-transfer.observed_at>=maximum_age)return false;
    const auto running=measured.slot==BootSlot::a?geometry.a:geometry.b;
    return measured.address==running.address&&measured.capacity==running.capacity&&
        ota_image_fits(policy,geometry,measured.slot,transfer.image);
}
#ifdef ESP_PLATFORM
// Shared read-only exact target resolution; not authorization to write.
[[nodiscard]] esp_partition_t const* sdk_ota_staging_target(OtaLayoutPolicy const&,
    candidate::UpdateRequest const&,bool candidate_selected=false) noexcept;
// Explicit synchronous read-only sampling; serialized exclusive access to
// partition/update metadata required. Never called from thermal control
// or a network callback. No cached observation is restamped. The caller
// passes the exact completed sample tick to the existing BootEvidenceOwner.
class SdkBootObserver final {
    const BootAttestationPort authority_;
    const OtaLayoutPolicy layout_;
    const candidate::Tick inspection_duration_;
    const BootHardwarePolicy hardware_policy_;
    std::optional<OtaGeometry> geometry_{};
    std::optional<BootPartitionObservation> measurement_{};
    std::optional<candidate::BootEvidence> evidence_{};
    std::optional<candidate::Tick> last_tick_{};
    bool busy_{},terminal_{};
public:
    explicit SdkBootObserver(BootAttestationPort authority={},OtaLayoutPolicy layout={},
        candidate::Tick maximum_inspection_duration=0,BootHardwarePolicy hardware_policy={}) noexcept:
        authority_(authority),layout_(layout),inspection_duration_(maximum_inspection_duration),
        hardware_policy_(hardware_policy){}
    SdkBootObserver(SdkBootObserver const&)=delete;
    SdkBootObserver& operator=(SdkBootObserver const&)=delete;
    [[nodiscard]] std::optional<BootPartitionObservation> sample(candidate::Tick maximum_duration,
        bool local_approval) noexcept;
    [[nodiscard]] bool inspect_target(candidate::VerifiedTransfer const&) noexcept;
    // Read-only exact predecessor resolution; caller authenticates bytes.
    [[nodiscard]] esp_partition_t const* rollback_target(candidate::UpdateRequest const&,bool rejected) const noexcept;
    [[nodiscard]] OtaTargetInspectionPort target_port() & noexcept;
    OtaTargetInspectionPort target_port() &&=delete;
    // Original completion floor, not a refreshed observation timestamp.
    [[nodiscard]] std::optional<candidate::Tick> completed_sample_tick() const noexcept {
        return !busy_&&!terminal_&&measurement_&&evidence_?last_tick_:std::nullopt;
    }
    [[nodiscard]] candidate::BootEvidenceSource source() & noexcept;
    candidate::BootEvidenceSource source() &&=delete;
};
#endif
}
