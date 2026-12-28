#pragma once
#include "leased_ota_stager.hpp"
#include "nvs_installed_manifest.hpp"
namespace thm::qualification {
// Canonical, provisioned idle marker or exact pending/completed record.
// This is historical correlation, not a trusted antirollback anchor.
// No automatic reset, recovery, namespace creation or replay across boot.
using OtaSelectionJournalBytes=std::array<std::uint8_t,239>;
[[nodiscard]] constexpr OtaSelectionJournalBytes idle_selection_record() noexcept {
    return {'T','H','J','1',0};
}
[[nodiscard]] inline std::optional<OtaSelectionJournalBytes> selection_record(
    OtaStagedReceipt const& r,bool complete) noexcept {
    auto const& intent=r.request.intent;
    if(!intent.sequence||!intent.mode_generation||!intent.config_generation||
       !r.ticket.sequence||r.completed_at>=intent.expiry||
       r.request.image!=r.manifest.manifest.image||r.request.rollback!=r.manifest.manifest.rollback)return {};
    const auto manifest=encode_installed_manifest(r.manifest);
    if(!decode_installed_manifest(manifest,r.request.image.target))return {};
    auto bytes=idle_selection_record();bytes[4]=complete?2:1;
    std::size_t pos=5;
    for(auto field:{intent.sequence,intent.mode_generation,intent.config_generation,
        intent.expiry,r.ticket.sequence,r.completed_at}){
        for(unsigned i=0;i<8;++i)bytes[pos++]=static_cast<std::uint8_t>(field>>((7-i)*8));
    }
    for(auto b:manifest)bytes[pos++]=b;
    return bytes;
}
// Historical decoder: reconstruct correlation fields only. Old ticks and
// tickets are never admitted as live authority after a reboot.
struct HistoricalOtaSelection {
    OtaStagedReceipt receipt{};
    bool completed{};
};
[[nodiscard]] inline std::optional<HistoricalOtaSelection> decode_selection_record(
    OtaSelectionJournalBytes const& bytes) noexcept {
    using namespace candidate;
    if(bytes[0]!='T'||bytes[1]!='H'||bytes[2]!='J'||bytes[3]!='1'||
       (bytes[4]!=1&&bytes[4]!=2))return {};
    std::size_t pos=5;
    auto next=[&]() noexcept {
        std::uint64_t v{};
        for(unsigned i=0;i<8;++i)v=(v<<8)|bytes[pos++];
        return v;
    };
    MaintenanceIntent intent{next(),next(),next(),next()};
    FlashTicket ticket{next()};
    const auto completed_at=next();
    InstalledManifestBytes wire{};
    for(auto& b:wire)b=bytes[pos++];
    // Canonical V1 image target follows domain, product, security
    // version, digest and byte length.
    const auto manifest=decode_installed_manifest(wire,static_cast<BootSlot>(wire[72]));
    if(!manifest)return {};
    HistoricalOtaSelection result{{{intent,manifest->manifest.image,manifest->manifest.rollback},
        ticket,*manifest,completed_at},bytes[4]==2};
    if(selection_record(result.receipt,result.completed)!=bytes)return {};
    return result;
}
// Terminal markers 3/4 retain completed and 5/6 retain incomplete
// original transactions, for candidate/predecessor respectively.
// Not an antirollback anchor or standalone proof of boot history.
[[nodiscard]] inline std::optional<HistoricalOtaSelection> decode_retired_record(OtaSelectionJournalBytes bytes) noexcept {
    if(bytes[4]<3||bytes[4]>6)return {};
    bytes[4]=bytes[4]<=4?2:1;return decode_selection_record(bytes);
}
[[nodiscard]] inline bool journal_allows_stage(OtaSelectionJournalBytes const& bytes,
    candidate::UpdateRequest const& next) noexcept {
    if(bytes==idle_selection_record())return true;
    const auto retired=decode_retired_record(bytes);
    if(!retired)return false;
    auto const& old=retired->receipt.request;
    const bool candidate_retired=bytes[4]==3||bytes[4]==5;
    const auto slot=candidate_retired?old.image.target:old.rollback.slot;
    const auto& digest=candidate_retired?old.image.digest:old.rollback.digest;
    return next.rollback.generation>old.rollback.generation&&next.rollback.slot==slot&&
        next.rollback.digest==digest&&next.image.layout==old.image.layout&&next.image.target!=slot;
}
enum class OtaRecoveryPhase : std::uint8_t {
    unavailable,idle,awaiting_new_boot,candidate_pending,candidate_confirmed,
    candidate_rejected,predecessor_running,retired_history
};
struct OtaRecoveryView {
    OtaRecoveryPhase phase{OtaRecoveryPhase::unavailable};
    // Journal completion is historical local data, not proof that the
    // selector succeeded or that a candidate ever booted.
    bool journal_completed{};
    std::optional<candidate::BootIdentity> running{};
    std::optional<candidate::BootValidation> sdk_validation{};
    std::optional<candidate::Tick> observed_at{},completed_at{};
};
// Boot evidence must come from independently qualified current-boot
// observation and exact partition readback, not the journal. This pure
// classification never emits selection evidence, a health approval,
// rollback confirmation, or permission to retire the journal.
[[nodiscard]] inline OtaRecoveryView reconcile_ota_record(OtaSelectionJournalBytes const& bytes,
    candidate::ImageTrustPolicy const& policy,InstalledManifest const& installed,
    BootPartitionObservation const& measured,candidate::BootEvidence const& boot,
    candidate::Tick current_tick,candidate::Tick maximum_age) noexcept {
    using namespace candidate;
    using P=OtaRecoveryPhase;
    if(bytes==idle_selection_record())return {P::idle,false,{}};
    if(const auto retired=decode_retired_record(bytes))return {P::retired_history,retired->completed,{}};
    const auto record=decode_selection_record(bytes);
    if(!record||!maximum_age||!known_digest(policy.trusted_key)||!policy.product||!policy.layout||
       !policy.minimum_security_version||!policy.maximum_image_bytes)return {};
    auto const& r=record->receipt.request;
    auto const& m=record->receipt.manifest;
    if(encode_installed_manifest(installed)!=encode_installed_manifest(m)||
       m.manifest.product!=policy.product||m.manifest.security_version<policy.minimum_security_version||
       r.image.layout!=policy.layout||r.image.bytes>policy.maximum_image_bytes||
       sodium_init()<0||crypto_sign_verify_detached(m.signature.data(),encode_manifest(m.manifest).data(),
       ManifestBytes{}.size(),policy.trusted_key.data())!=0)return {};
    if(measured.layout!=policy.layout||!known_digest(measured.sdk_digest)||!measured.address||
       !measured.capacity||!measured.sdk_rollback_enabled||
       boot.observed_at!=measured.observed_at||current_tick<boot.observed_at||
       current_tick-boot.observed_at>=maximum_age||
       boot.security!=BootSecurity::verified||!hardware_consistent(measured,boot,{})||
       !known_slot(measured.slot)||boot.running.slot!=measured.slot||!boot.running.generation||
       !known_digest(boot.running.digest)||boot.running.generation<r.rollback.generation||
       (measured.sdk_validation!=BootValidation::pending&&measured.sdk_validation!=BootValidation::confirmed&&
        measured.sdk_validation!=BootValidation::rejected)||
       (boot.validation!=BootValidation::pending&&boot.validation!=BootValidation::confirmed&&
        boot.validation!=BootValidation::rejected))return {};
    const auto view=[&](P phase) noexcept {return OtaRecoveryView{phase,record->completed,boot.running,measured.sdk_validation,boot.observed_at,{}};};
    const bool predecessor=boot.running.slot==r.rollback.slot&&boot.running.digest==r.rollback.digest;
    const bool candidate_running=boot.running.slot==r.image.target&&boot.running.digest==r.image.digest;
    if(predecessor&&boot.validation==BootValidation::confirmed&&measured.sdk_validation==BootValidation::confirmed){
        // Before reboot the candidate may already be selected. The old
        // generation cannot establish a post-reboot outcome.
        if(boot.running.generation==r.rollback.generation)return view(P::awaiting_new_boot);
        if(measured.sdk_running_selected&&boot.rollback_eligible)return view(P::predecessor_running);
        return {};
    }
    if(!candidate_running||boot.running.generation<=r.rollback.generation||r.image.bytes>measured.capacity)return {};
    if(boot.validation==BootValidation::rejected)return view(P::candidate_rejected);
    if(!measured.sdk_running_selected)return {};
    if(boot.validation==BootValidation::pending&&
       (measured.sdk_validation==BootValidation::pending||measured.sdk_validation==BootValidation::confirmed))
        return view(P::candidate_pending);
    if(boot.validation==BootValidation::confirmed&&measured.sdk_validation==BootValidation::confirmed&&
       boot.rollback_eligible)return view(P::candidate_confirmed);
    return {};
}
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
class NvsOtaSelectionJournal final {
    std::optional<OtaSelectionJournalBytes> record_{},stage_base_{};
    std::optional<candidate::UpdateRequest> stage_request_{};
    bool attempted_{},completed_{},terminal_{},busy_{};
    [[nodiscard]] static std::optional<OtaSelectionJournalBytes> read_existing() noexcept;
    [[nodiscard]] static ManifestCommit replace(OtaSelectionJournalBytes const&,OtaSelectionJournalBytes const&) noexcept;
#ifdef ESP_PLATFORM
    friend class SdkBootConfirmation;
    [[nodiscard]] ManifestCommit retire_confirmed(OtaSelectionJournalBytes const&,bool rolled_back,candidate::Tick not_before,candidate::Tick deadline) noexcept;
#endif
public:
    NvsOtaSelectionJournal() noexcept=default;
    NvsOtaSelectionJournal(NvsOtaSelectionJournal const&)=delete;
    NvsOtaSelectionJournal& operator=(NvsOtaSelectionJournal const&)=delete;
    [[nodiscard]] bool idle() noexcept;
    [[nodiscard]] bool admit_staging(candidate::UpdateRequest const&) noexcept;
    [[nodiscard]] bool staging_consistent(candidate::UpdateRequest const&) noexcept;
    // Read-only historical snapshot, never restores a live ticket.
    [[nodiscard]] std::optional<OtaSelectionJournalBytes> historical(bool local_approval) noexcept;
    [[nodiscard]] ManifestCommit prepare(OtaStagedReceipt const&) noexcept;
    [[nodiscard]] ManifestCommit complete(OtaStagedReceipt const&) noexcept;
    [[nodiscard]] bool consistent(OtaStagedReceipt const&) noexcept;
};
#endif
#ifdef ESP_PLATFORM
// Fresh actual SDK sample bracketed by exact journal and installed
// manifest snapshots. Never marks an image valid, reboots or mutates NVS.
[[nodiscard]] OtaRecoveryView inspect_sdk_ota_recovery(NvsOtaSelectionJournal&,SdkBootObserver&,
    candidate::ImageTrustPolicy const&,candidate::Tick maximum_duration,bool local_approval) noexcept;
#endif
}
