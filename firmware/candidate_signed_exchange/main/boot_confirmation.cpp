#include "boot_confirmation.hpp"
#include "platform_clock.hpp"
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
bool matches(BootConfirmationSample const& sample,BootValidation expected,Tick began,Tick now) noexcept {
    const auto record=decode_selection_record(sample.record);
    auto const& v=sample.view;
    if(!record||!record->completed||!v.journal_completed||!v.running||!v.observed_at||!v.completed_at||
       v.sdk_validation!=expected||*v.observed_at<began||*v.completed_at<*v.observed_at||*v.completed_at>now)
        return false;
    auto const& r=record->receipt.request;
    return v.running->generation>r.rollback.generation&&v.running->slot==r.image.target&&
        v.running->digest==r.image.digest&&v.phase==(expected==BootValidation::pending?
            OtaRecoveryPhase::candidate_pending:OtaRecoveryPhase::candidate_confirmed);
}
}
BootConfirmationResult BootConfirmationOwner::confirm(BootConfirmationAuthority authority,Tick duration,bool approval) noexcept {
    using R=BootConfirmationResult;
    if(attempted_||busy_||!approval||!duration||!backend_.context||!backend_.sample||
       !backend_.mark_valid||!backend_.clock||!authority.context||!authority.check)return R::refused;
    Busy busy(busy_);attempted_=true;
    auto floor=backend_.clock(backend_.context);
    const auto deadline=platform_deadline(floor,duration);
    if(!deadline)return R::refused;
    auto now=[&]() noexcept -> std::optional<Tick>{
        const auto tick=backend_.clock(backend_.context);
        if(!tick||*tick<*floor||*tick>=*deadline)return {};
        floor=tick;return tick;
    };
    const auto began=*floor;
    const auto before=backend_.sample(backend_.context,*deadline);
    auto tick=now();
    if(!before||!tick||!matches(*before,BootValidation::pending,began,*tick)||
       !authority.check(authority.context,*before,*tick))return R::refused;
    const auto admitted=now();
    if(!admitted)return R::refused;
    // Mutation attempted: missing or contradictory evidence is unknown.
    // Never retry or clear the journal.
    if(!backend_.mark_valid(backend_.context,*before,*admitted,*deadline))return R::unknown;
    const auto after_start=now();
    if(!after_start)return R::unknown;
    const auto after=backend_.sample(backend_.context,*deadline);
    tick=now();
    if(!after||!tick||!matches(*after,BootValidation::confirmed,*after_start,*tick)||
       after->record!=before->record||after->view.running!=before->view.running||
       !authority.check(authority.context,*after,*tick)||!now())return R::unknown;
    return R::confirmed;
}
}
#ifdef ESP_PLATFORM
#include "esp_ota_ops.h"
namespace thm::qualification {
SdkBootConfirmation::SdkBootConfirmation(NvsOtaSelectionJournal& journal,SdkBootObserver& observer,
    ImageTrustPolicy policy) noexcept:journal_(journal),observer_(observer),policy_(policy),
    owner_({this,[](void* p,Tick deadline) noexcept{return static_cast<SdkBootConfirmation*>(p)->sample(deadline);},
        [](void* p,BootConfirmationSample const& s,Tick not_before,Tick deadline) noexcept{
            return static_cast<SdkBootConfirmation*>(p)->mark_valid(s,not_before,deadline);
        },[](void*) noexcept{return platform_monotonic_tick();}}){}
std::optional<BootConfirmationSample> SdkBootConfirmation::sample(Tick deadline) noexcept {
    const auto start=platform_monotonic_tick();
    if(!start||*start>=deadline)return {};
    const auto raw=journal_.historical(true);
    const auto before=platform_monotonic_tick();
    if(!raw||!before||*before<*start||*before>=deadline)return {};
    auto view=inspect_sdk_ota_recovery(journal_,observer_,policy_,deadline-*before,true);
    if(!view.completed_at||*view.completed_at<*before||journal_.historical(true)!=raw)return {};
    const auto done=platform_monotonic_tick();
    if(!done||*done<*view.completed_at||*done>=deadline)return {};
    view.completed_at=done;
    return BootConfirmationSample{*raw,view};
}
bool SdkBootConfirmation::mark_valid(BootConfirmationSample const& sample,Tick not_before,Tick deadline) noexcept {
    const auto start=platform_monotonic_tick();
    if(!start||*start<not_before||*start>=deadline||journal_.historical(true)!=sample.record||
       !sample.view.running||!sample.view.completed_at||*sample.view.completed_at>not_before)return false;
    const auto record=decode_selection_record(sample.record);
    if(!record||!record->completed)return false;
    NvsInstalledManifest installed;
    if(!installed.open_existing(true))return false;
    const auto source=installed.source();
    const auto manifest=source.read(source.context,sample.view.running->slot);
    installed.close();
    if(!manifest||encode_installed_manifest(*manifest)!=encode_installed_manifest(record->receipt.manifest)||
       journal_.historical(true)!=sample.record)return false;
    const auto* running=esp_ota_get_running_partition();
    esp_ota_img_states_t state{};
    if(!running||esp_ota_get_boot_partition()!=running||esp_ota_get_app_partition_count()!=2||
       running->type!=ESP_PARTITION_TYPE_APP||
       running->subtype!=(sample.view.running->slot==BootSlot::a?
            ESP_PARTITION_SUBTYPE_APP_OTA_0:ESP_PARTITION_SUBTYPE_APP_OTA_1)||
       esp_ota_get_state_partition(running,&state)!=ESP_OK||state!=ESP_OTA_IMG_PENDING_VERIFY)return false;
    const auto now=platform_monotonic_tick();
    if(!now||*now<*start||*now>=deadline)return false;
    // SDK 6.1.1 may advance eFuse security version with antirollback.
#if defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
    return false;
#else
    return esp_ota_mark_app_valid_cancel_rollback()==ESP_OK;
#endif
}
BootConfirmationResult SdkBootConfirmation::confirm(BootConfirmationAuthority authority,Tick duration,bool approval) noexcept {
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE || defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
    approval=false;
#endif
    return owner_.confirm(authority,duration,approval);
}
}
#endif
