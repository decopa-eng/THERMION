#include "nvs_ota_selection_journal.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
#endif
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
namespace {
constexpr char partition[]="thm_local",space[]="ota_select",key[]="transaction";
struct Close {nvs_handle_t h;~Close(){nvs_close(h);}};
struct Busy {bool& f;explicit Busy(bool& value) noexcept:f(value){f=true;}~Busy(){f=false;}};
std::optional<OtaSelectionJournalBytes> read(nvs_handle_t h) noexcept {
    OtaSelectionJournalBytes bytes{};std::size_t size=bytes.size();
    if(nvs_get_blob(h,key,bytes.data(),&size)!=ESP_OK||size!=bytes.size())return {};
    return bytes;
}
}
std::optional<OtaSelectionJournalBytes> NvsOtaSelectionJournal::read_existing() noexcept {
    nvs_handle_t h{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&h)!=ESP_OK||!h)return {};
    Close close{h};return read(h);
}
ManifestCommit NvsOtaSelectionJournal::replace(OtaSelectionJournalBytes const& old,
    OtaSelectionJournalBytes const& next) noexcept {
    using R=ManifestCommit;
    if(read_existing()!=old)return R::refused;
    {
        nvs_handle_t h{};
        if(nvs_open_from_partition(partition,space,NVS_READWRITE,&h)!=ESP_OK||!h)return R::refused;
        Close close{h};
        if(read(h)!=old)return R::refused;
        if(nvs_set_blob(h,key,next.data(),next.size())!=ESP_OK||nvs_commit(h)!=ESP_OK||read(h)!=next)
            return R::unknown;
    }
    return read_existing()==next?R::committed:R::unknown;
}
std::optional<OtaSelectionJournalBytes> NvsOtaSelectionJournal::historical(bool approval) noexcept {
    if(busy_||!approval)return {};
    Busy busy(busy_);return read_existing();
}
bool NvsOtaSelectionJournal::idle() noexcept {
    if(busy_||attempted_||terminal_)return false;
    Busy busy(busy_);
    return read_existing()==idle_selection_record();
}
bool NvsOtaSelectionJournal::admit_staging(candidate::UpdateRequest const& r) noexcept {
    if(busy_||attempted_||terminal_||stage_base_)return false;
    Busy busy(busy_);
    const auto base=read_existing();
    if(!base||!journal_allows_stage(*base,r))return false;
    stage_base_=base;stage_request_=r;return true;
}
bool NvsOtaSelectionJournal::staging_consistent(candidate::UpdateRequest const& r) noexcept {
    if(busy_||attempted_||terminal_||!stage_base_||!stage_request_)return false;
    Busy busy(busy_);
    if(*stage_request_!=r||read_existing()!=stage_base_){terminal_=true;return false;}
    return true;
}
ManifestCommit NvsOtaSelectionJournal::prepare(OtaStagedReceipt const& r) noexcept {
    using R=ManifestCommit;
    if(busy_||attempted_||terminal_)return R::refused;
    Busy busy(busy_);attempted_=true;
    const auto next=selection_record(r,false);
    if(!next)return R::refused;
    if(!stage_base_||!stage_request_||*stage_request_!=r.request||
       !journal_allows_stage(*stage_base_,r.request)){terminal_=true;return R::refused;}
    const auto result=replace(*stage_base_,*next);
    if(result==R::committed)record_=next;
    else terminal_=true;
    return result;
}
ManifestCommit NvsOtaSelectionJournal::complete(OtaStagedReceipt const& r) noexcept {
    using R=ManifestCommit;
    if(busy_||terminal_||completed_||!record_)return R::refused;
    Busy busy(busy_);
    const auto pending=selection_record(r,false),next=selection_record(r,true);
    if(!next||pending!=record_){terminal_=true;return R::refused;}
    const auto result=replace(*record_,*next);
    if(result==R::committed){record_=next;completed_=true;}
    else terminal_=true;
    return result;
}
bool NvsOtaSelectionJournal::consistent(OtaStagedReceipt const& r) noexcept {
    if(busy_||terminal_||!record_)return false;
    Busy busy(busy_);
    if(selection_record(r,completed_)!=record_||read_existing()!=record_){terminal_=true;return false;}
    return true;
}
#ifdef ESP_PLATFORM
ManifestCommit NvsOtaSelectionJournal::retire_confirmed(OtaSelectionJournalBytes const& expected,
    bool rolled_back,candidate::Tick not_before,candidate::Tick deadline) noexcept {
    using R=ManifestCommit;
    if(busy_||attempted_||terminal_||stage_base_)return R::refused;
    Busy busy(busy_);attempted_=true;terminal_=true;
    const auto record=decode_selection_record(expected);
    if(!record||read_existing()!=expected)return R::refused;
    auto retired=expected;
    retired[4]=record->completed?(rolled_back?4:3):(rolled_back?6:5);
    {
        nvs_handle_t h{};
        if(nvs_open_from_partition(partition,space,NVS_READWRITE,&h)!=ESP_OK||!h)return R::refused;
        Close close{h};
        if(read(h)!=expected)return R::refused;
        const auto tick=platform_monotonic_tick();
        if(!tick||*tick<not_before||*tick>=deadline)return R::refused;
        if(nvs_set_blob(h,key,retired.data(),retired.size())!=ESP_OK||nvs_commit(h)!=ESP_OK||
           read(h)!=retired)return R::unknown;
        not_before=*tick;
    }
    if(read_existing()!=retired)return R::unknown;
    const auto done=platform_monotonic_tick();
    return done&&*done>=not_before&&*done<deadline?R::committed:R::unknown;
}
OtaRecoveryView inspect_sdk_ota_recovery(NvsOtaSelectionJournal& journal,SdkBootObserver& observer,
    candidate::ImageTrustPolicy const& policy,candidate::Tick duration,bool approval) noexcept {
    using namespace candidate;
    if(!approval||!duration)return {};
    const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
    if(!deadline)return {};
    const auto raw=journal.historical(true);
    if(!raw)return {};
    const auto retired=decode_retired_record(*raw);
    if(*raw==idle_selection_record()||retired){
        if(journal.historical(true)!=raw)return {};
        const auto end=platform_monotonic_tick();
        return end&&*end>=*start&&*end<*deadline?OtaRecoveryView{*raw==idle_selection_record()?
            OtaRecoveryPhase::idle:OtaRecoveryPhase::retired_history,retired&&retired->completed,{}}:OtaRecoveryView{};
    }
    const auto record=decode_selection_record(*raw);
    if(!record)return {};
    NvsInstalledManifest installed;
    if(!installed.open_existing(true))return {};
    const auto source=installed.source();
    const auto slot=record->receipt.request.image.target;
    const auto before=source.read(source.context,slot);
    if(!before)return {};
    // Retire the read handle before the boot authority accesses NVS.
    installed.close();
    const auto tick=platform_monotonic_tick();
    if(!tick||*tick<*start||*tick>=*deadline)return {};
    const auto measured=observer.sample(*deadline-*tick,true);
    const auto evidence_source=observer.source();
    const auto evidence=evidence_source.read(evidence_source.context);
    const auto sample_done=observer.completed_sample_tick();
    if(!measured||!evidence||!sample_done||measured->observed_at<*tick||
       *sample_done<measured->observed_at||*sample_done>=*deadline)return {};
    NvsInstalledManifest check;
    if(!check.open_existing(true))return {};
    const auto after_source=check.source();
    const auto after=after_source.read(after_source.context,slot);
    check.close();
    if(!after||encode_installed_manifest(*before)!=encode_installed_manifest(*after)||
       journal.historical(true)!=raw)return {};
    const auto now=platform_monotonic_tick();
    if(!now||*now<*sample_done||*now>=*deadline)return {};
    auto result=reconcile_ota_record(*raw,policy,*after,*measured,*evidence,*now,duration);
    const auto final=platform_monotonic_tick();
    if(!final||*final<*now||*final>=*deadline||journal.historical(true)!=raw)return {};
    // Signature verification is outside the previous manifest snapshot.
    // Recheck the exact persisted manifest before publishing the diagnosis.
    NvsInstalledManifest final_manifest;
    if(!final_manifest.open_existing(true))return {};
    const auto final_source=final_manifest.source();
    const auto persisted=final_source.read(final_source.context,slot);
    final_manifest.close();
    if(!persisted||encode_installed_manifest(*persisted)!=encode_installed_manifest(*after)||
       journal.historical(true)!=raw)return {};
    const auto done=platform_monotonic_tick();
    if(!done||*done<*final||*done>=*deadline)return {};
    result.completed_at=done;return result;
}
#endif
}
#endif
