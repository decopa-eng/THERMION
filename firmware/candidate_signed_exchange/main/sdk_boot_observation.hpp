#pragma once
#include "thm/boot_evidence_owner.hpp"
#include "ota_layout_policy.hpp"
namespace thm::qualification {
// ESP-IDF application-image digest domain, NOT the manifest's digest of
// the complete signed transfer bytes. Never substitute one for the other.
struct BootPartitionObservation {
    candidate::BootSlot slot{};
    std::uint32_t address{},capacity{};
    candidate::ImageDigest sdk_digest{};
    candidate::BootValidation sdk_validation{};
    candidate::Tick observed_at{};
    bool sdk_rollback_possible{};
    std::uint64_t layout{};
    constexpr bool operator==(BootPartitionObservation const&) const noexcept=default;
};
// Borrowed trusted platform authority must independently establish the
// boot generation, exact mapping between SDK image and manifest digests,
// application self-test and boot security. Merely echoing this sample or
// observing ESP_OTA_IMG_VALID is not such an authority.
struct BootAttestation {
    BootPartitionObservation measured{};
    candidate::BootEvidence evidence{};
};
struct BootAttestationPort {
    void* context{};
    std::optional<BootAttestation> (*read)(void*,BootPartitionObservation const&) noexcept{};
};
[[nodiscard]] inline std::optional<candidate::BootEvidence> bind_boot_observation(
    BootPartitionObservation const& m,BootAttestationPort authority) noexcept {
    using namespace candidate;
    if(!authority.context||!authority.read||!m.layout||!known_slot(m.slot)||!m.address||!m.capacity||
       !known_digest(m.sdk_digest)||
       (m.sdk_validation!=BootValidation::pending&&m.sdk_validation!=BootValidation::confirmed&&
        m.sdk_validation!=BootValidation::rejected))return {};
    const auto a=authority.read(authority.context,m);
    if(!a||a->measured!=m)return {};
    auto const& e=a->evidence;
    if(!e.running.generation||e.running.slot!=m.slot||!known_digest(e.running.digest)||
       e.observed_at!=m.observed_at||
       (e.security!=BootSecurity::unknown&&e.security!=BootSecurity::verified&&e.security!=BootSecurity::failed)||
       (e.validation!=BootValidation::pending&&e.validation!=BootValidation::confirmed&&e.validation!=BootValidation::rejected)||
       (e.validation==BootValidation::confirmed&&m.sdk_validation!=BootValidation::confirmed)||
       (m.sdk_validation==BootValidation::rejected&&e.validation!=BootValidation::rejected)||
       (e.rollback_eligible&&(!m.sdk_rollback_possible||e.security!=BootSecurity::verified||
         e.validation!=BootValidation::confirmed)))return {};
    return e;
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
       !measured.sdk_rollback_possible||boot.validation!=BootValidation::confirmed||
       boot.security!=BootSecurity::verified||!boot.rollback_eligible||
       !boot.running.generation||!known_digest(boot.running.digest)||
       boot.running.slot!=measured.slot||boot.running!=transfer.rollback||
       boot.observed_at!=measured.observed_at||transfer.observed_at>measured.observed_at||
       measured.observed_at-transfer.observed_at>=maximum_age)return false;
    const auto running=measured.slot==BootSlot::a?geometry.a:geometry.b;
    return measured.address==running.address&&measured.capacity==running.capacity&&
        ota_image_fits(policy,geometry,measured.slot,transfer.image);
}
#ifdef ESP_PLATFORM
// Explicit synchronous read-only sampling; serialized exclusive access to
// partition/update metadata required. Never called from thermal control
// or a network callback. No cached observation is restamped. The caller
// passes the exact completed sample tick to the existing BootEvidenceOwner.
class SdkBootObserver final {
    const BootAttestationPort authority_;
    const OtaLayoutPolicy layout_;
    const candidate::Tick inspection_duration_;
    std::optional<OtaGeometry> geometry_{};
    std::optional<BootPartitionObservation> measurement_{};
    std::optional<candidate::BootEvidence> evidence_{};
    std::optional<candidate::Tick> last_tick_{};
    bool busy_{},terminal_{};
public:
    explicit SdkBootObserver(BootAttestationPort authority={},OtaLayoutPolicy layout={},
        candidate::Tick maximum_inspection_duration=0) noexcept:
        authority_(authority),layout_(layout),inspection_duration_(maximum_inspection_duration){}
    SdkBootObserver(SdkBootObserver const&)=delete;
    SdkBootObserver& operator=(SdkBootObserver const&)=delete;
    [[nodiscard]] std::optional<BootPartitionObservation> sample(candidate::Tick maximum_duration,
        bool local_approval) noexcept;
    [[nodiscard]] bool inspect_target(candidate::VerifiedTransfer const&) noexcept;
    [[nodiscard]] OtaTargetInspectionPort target_port() & noexcept;
    OtaTargetInspectionPort target_port() &&=delete;
    [[nodiscard]] candidate::BootEvidenceSource source() & noexcept;
    candidate::BootEvidenceSource source() &&=delete;
};
#endif
}
