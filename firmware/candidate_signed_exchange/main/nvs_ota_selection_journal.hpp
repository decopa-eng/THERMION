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
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
class NvsOtaSelectionJournal final {
    std::optional<OtaSelectionJournalBytes> record_{};
    bool attempted_{},completed_{},terminal_{},busy_{};
    [[nodiscard]] static std::optional<OtaSelectionJournalBytes> read_existing() noexcept;
    [[nodiscard]] static ManifestCommit replace(OtaSelectionJournalBytes const&,OtaSelectionJournalBytes const&) noexcept;
public:
    NvsOtaSelectionJournal() noexcept=default;
    NvsOtaSelectionJournal(NvsOtaSelectionJournal const&)=delete;
    NvsOtaSelectionJournal& operator=(NvsOtaSelectionJournal const&)=delete;
    [[nodiscard]] bool idle() noexcept;
    [[nodiscard]] ManifestCommit prepare(OtaStagedReceipt const&) noexcept;
    [[nodiscard]] ManifestCommit complete(OtaStagedReceipt const&) noexcept;
    [[nodiscard]] bool consistent(OtaStagedReceipt const&) noexcept;
};
#endif
}
