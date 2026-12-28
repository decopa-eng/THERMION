#include "boot_confirmation.hpp"
#include "signed_ota_archive.hpp"
#include "platform_clock.hpp"
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
bool matches(BootConfirmationSample const& sample,BootValidation expected,Tick began,Tick now,bool permit_pending=false) noexcept {
    const auto record=decode_selection_record(sample.record);
    auto const& v=sample.view;
    if(!record||(!record->completed&&!permit_pending)||record->completed!=v.journal_completed||!v.running||!v.observed_at||!v.completed_at||
       v.sdk_validation!=expected||*v.observed_at<began||*v.completed_at<*v.observed_at||*v.completed_at>now)
        return false;
    auto const& r=record->receipt.request;
    return v.running->generation>r.rollback.generation&&v.running->slot==r.image.target&&
        v.running->digest==r.image.digest&&v.phase==(expected==BootValidation::pending?
            OtaRecoveryPhase::candidate_pending:OtaRecoveryPhase::candidate_confirmed);
}
// Incomplete original journal remains incomplete even after a boot verdict.
template<class Authority>
bool incomplete_allowed(Authority const& a,BootConfirmationSample const& s,Tick tick) noexcept {
    const auto record=decode_selection_record(s.record);
    return record&&(record->completed||(a.pending_reconciliation&&a.pending_reconciliation(a.context,s,tick)));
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
    if(!before||!tick||!matches(*before,BootValidation::pending,began,*tick,true)||
       !authority.check(authority.context,*before,*tick)||!incomplete_allowed(authority,*before,*tick))return R::refused;
    const auto admitted=now();
    if(!admitted)return R::refused;
    // Mutation attempted: missing or contradictory evidence is unknown.
    // Never retry or clear the journal.
    if(!backend_.mark_valid(backend_.context,*before,*admitted,*deadline))return R::unknown;
    const auto after_start=now();
    if(!after_start)return R::unknown;
    const auto after=backend_.sample(backend_.context,*deadline);
    tick=now();
    if(!after||!tick||!matches(*after,BootValidation::confirmed,*after_start,*tick,true)||
       after->record!=before->record||after->view.running!=before->view.running||
       !authority.check(authority.context,*after,*tick)||!incomplete_allowed(authority,*after,*tick)||!now())return R::unknown;
    return R::confirmed;
}
// The backend is responsible for actual predecessor signature, bytes,
// SDK selection and geometry verification in both samples.
namespace {
bool rollback_matches(BootRollbackSample const& sample,BootValidation expected,Tick began,Tick now) noexcept {
    const auto record=decode_selection_record(sample.current.record);
    auto const& v=sample.current.view;
    if(!record||record->completed!=v.journal_completed||!v.running||
       !v.observed_at||!v.completed_at||v.phase!=OtaRecoveryPhase::candidate_rejected||
       v.sdk_validation!=expected||*v.observed_at<began||*v.completed_at<*v.observed_at||*v.completed_at>now)return false;
    auto const& r=record->receipt.request;
    auto const& prior=sample.predecessor.manifest;
    return v.running->generation>r.rollback.generation&&v.running->slot==r.image.target&&
        v.running->digest==r.image.digest&&prior.image.target==r.rollback.slot&&
        prior.image.digest==r.rollback.digest&&prior.image.layout==r.image.layout&&
        prior.rollback.generation<r.rollback.generation&&
        decode_installed_manifest(encode_installed_manifest(sample.predecessor),r.rollback.slot).has_value();
}
}
BootRollbackResult BootConfirmationOwner::reject(BootRollbackAuthority authority,Tick duration,bool approval) noexcept {
    using R=BootRollbackResult;
    if(attempted_||busy_||!approval||!duration||!backend_.context||!backend_.clock||
       !rollback_.context||!rollback_.sample||!rollback_.mark_invalid||!authority.context||!authority.check)return R::refused;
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
    const auto before=rollback_.sample(rollback_.context,*deadline);
    auto tick=now();
    if(!before||!tick||!rollback_matches(*before,BootValidation::pending,began,*tick)||
       !authority.check(authority.context,*before,*tick)||!incomplete_allowed(authority,before->current,*tick))return R::refused;
    const auto admitted=now();
    if(!admitted)return R::refused;
    // Health admission may take time. Revalidate the actual signed current
    // and predecessor bytes after the callback, under the original deadline.
    const auto fresh=rollback_.sample(rollback_.context,*deadline);
    tick=now();
    if(!fresh||!tick||!rollback_matches(*fresh,BootValidation::pending,*admitted,*tick)||
       fresh->current.record!=before->current.record||fresh->current.view.running!=before->current.view.running||
       encode_installed_manifest(fresh->predecessor)!=encode_installed_manifest(before->predecessor)||
       !incomplete_allowed(authority,fresh->current,*tick))return R::refused;
    const auto final_admission=now();
    if(!final_admission)return R::refused;
    if(!rollback_.mark_invalid(rollback_.context,*fresh,*final_admission,*deadline))return R::unknown;
    const auto after_start=now();
    if(!after_start)return R::unknown;
    const auto after=rollback_.sample(rollback_.context,*deadline);
    tick=now();
    if(!after||!tick||!rollback_matches(*after,BootValidation::rejected,*after_start,*tick)||
       after->current.record!=before->current.record||after->current.view.running!=before->current.view.running||
       encode_installed_manifest(after->predecessor)!=encode_installed_manifest(before->predecessor)||
       !authority.check(authority.context,*after,*tick)||!incomplete_allowed(authority,after->current,*tick)||!now())return R::unknown;
    return R::predecessor_selected;
}
namespace {
bool retirement_matches(BootConfirmationSample const& s,Tick began,Tick now) noexcept {
    if(matches(s,BootValidation::confirmed,began,now))return true;
    const auto record=decode_selection_record(s.record);
    auto const& v=s.view;
    if(!record||record->completed!=v.journal_completed||!v.running||!v.observed_at||!v.completed_at||
       v.sdk_validation!=BootValidation::confirmed||*v.observed_at<began||
       *v.completed_at<*v.observed_at||*v.completed_at>now)return false;
    auto const& r=record->receipt.request;
    if(v.running->generation<=r.rollback.generation)return false;
    if(v.phase==OtaRecoveryPhase::candidate_confirmed)
        return !record->completed&&v.running->slot==r.image.target&&v.running->digest==r.image.digest;
    return v.phase==OtaRecoveryPhase::predecessor_running&&
        v.running->slot==r.rollback.slot&&v.running->digest==r.rollback.digest;
}
std::optional<BootIdentity> retirement_history(BootRetirementAuthority authority,
    BootConfirmationSample const& s,Tick now) noexcept {
    const auto record=decode_selection_record(s.record);
    if(!record||!authority.check(authority.context,s,now))return {};
    if(!record->completed&&(!authority.pending_reconciliation||
       !authority.pending_reconciliation(authority.context,s,now)))return {};
    if(s.view.phase==OtaRecoveryPhase::candidate_confirmed)return s.view.running;
    if(!authority.rejected_history||!s.view.running)return {};
    const auto history=authority.rejected_history(authority.context,s,now);
    if(!record||!history)return {};
    auto const& r=record->receipt.request;
    if(history->slot!=r.image.target||history->digest!=r.image.digest||
       history->generation<=r.rollback.generation||history->generation>=s.view.running->generation)return {};
    return history;
}
}
BootRetirementResult BootConfirmationOwner::retire(BootRetirementAuthority authority,Tick duration,bool approval) noexcept {
    using R=BootRetirementResult;
    if(attempted_||busy_||!approval||!duration||!backend_.context||!backend_.sample||
       !backend_.retire||!backend_.clock||!authority.context||!authority.check)return R::refused;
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
    if(!before||!tick||!retirement_matches(*before,began,*tick))return R::refused;
    const auto history=retirement_history(authority,*before,*tick);
    if(!history)return R::refused;
    const auto admitted=now();
    if(!admitted)return R::refused;
    const auto fresh=backend_.sample(backend_.context,*deadline);
    tick=now();
    if(!fresh||!tick||!retirement_matches(*fresh,*admitted,*tick)||
       fresh->record!=before->record||fresh->view.running!=before->view.running||
       fresh->view.phase!=before->view.phase||retirement_history(authority,*fresh,*tick)!=history)return R::refused;
    const auto final_admission=now();
    if(!final_admission)return R::refused;
    // The last external admission may itself consume time or observe a
    // changed boot/manifest. Re-measure after it, within the same deadline.
    // Exclusive maintenance ownership still spans this transaction.
    const auto final_sample=backend_.sample(backend_.context,*deadline);
    tick=now();
    if(!final_sample||!tick||!retirement_matches(*final_sample,*final_admission,*tick)||
       final_sample->record!=fresh->record||final_sample->view.running!=fresh->view.running||
       final_sample->view.phase!=fresh->view.phase)return R::refused;
    const auto result=backend_.retire(backend_.context,*final_sample,*tick,*deadline);
    if(result==ManifestCommit::refused)return R::refused;
    if(result!=ManifestCommit::committed||!now())return R::unknown;
    return R::retired;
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
        },[](void*) noexcept{return platform_monotonic_tick();},
        [](void* p,BootConfirmationSample const& s,Tick not_before,Tick deadline) noexcept{
            return static_cast<SdkBootConfirmation*>(p)->retire_confirmed(s,not_before,deadline);
        }},
        {this,[](void* p,Tick deadline) noexcept{return static_cast<SdkBootConfirmation*>(p)->rollback_sample(deadline);},
        [](void* p,BootRollbackSample const& s,Tick not_before,Tick deadline) noexcept{
            return static_cast<SdkBootConfirmation*>(p)->mark_invalid(s,not_before,deadline);
        }}){}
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
    if(!record||!matches(sample,BootValidation::pending,0,not_before,true))return false;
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
std::optional<BootRollbackSample> SdkBootConfirmation::rollback_sample(Tick deadline) noexcept {
    auto current=sample(deadline);
    if(!current||current->view.phase!=OtaRecoveryPhase::candidate_rejected||!current->view.completed_at||
       !current->view.sdk_validation)return {};
    const auto record=decode_selection_record(current->record);
    if(!record||record->completed!=current->view.journal_completed)return {};
    auto const& r=record->receipt.request;
    const bool rejected=current->view.sdk_validation==BootValidation::rejected;
    if(!rejected&&current->view.sdk_validation!=BootValidation::pending)return {};
    const auto* target=observer_.rollback_target(r,rejected);
    if(!target)return {};
    NvsInstalledManifest installed;
    if(!installed.open_existing(true))return {};
    const auto source=installed.source();
    const auto prior=source.read(source.context,r.rollback.slot);
    installed.close();
    if(!prior)return {};
    auto const& m=prior->manifest;
    if(m.product!=policy_.product||m.security_version<policy_.minimum_security_version||
       m.image.layout!=policy_.layout||m.image.target!=r.rollback.slot||m.image.digest!=r.rollback.digest||
       m.rollback.generation>=r.rollback.generation||!m.image.bytes||m.image.bytes>policy_.maximum_image_bytes||
       sodium_init()<0||crypto_sign_verify_detached(prior->signature.data(),encode_manifest(m).data(),
       ManifestBytes{}.size(),policy_.trusted_key.data())!=0)return {};
    const auto start=platform_monotonic_tick();
    if(!start||*start<*current->view.completed_at||*start>=deadline)return {};
    struct Context {esp_partition_t const* target;Tick floor;};
    Context context{target,*start};
    const BootByteReader reader{&context,
        [](void* p,std::size_t offset,std::span<std::uint8_t> out) noexcept{
            return esp_partition_read(static_cast<Context*>(p)->target,offset,out.data(),out.size())==ESP_OK;
        },[](void* p) noexcept -> std::optional<Tick>{
            auto& ctx=*static_cast<Context*>(p);const auto tick=platform_monotonic_tick();
            if(!tick||*tick<ctx.floor)return {};
            ctx.floor=*tick;return tick;
        }};
    if(!verify_partition_bytes(m.image.bytes,target->size,m.image.digest,*start,reader,deadline))return {};
    NvsInstalledManifest check;
    if(!check.open_existing(true))return {};
    const auto verify=check.source();
    const auto previous=verify.read(verify.context,r.rollback.slot);
    const auto candidate_manifest=verify.read(verify.context,r.image.target);
    check.close();
    if(!previous||!candidate_manifest||encode_installed_manifest(*previous)!=encode_installed_manifest(*prior)||
       encode_installed_manifest(*candidate_manifest)!=encode_installed_manifest(record->receipt.manifest)||
       observer_.rollback_target(r,rejected)!=target||journal_.historical(true)!=current->record)return {};
    const auto done=platform_monotonic_tick();
    if(!done||*done<context.floor||*done>=deadline)return {};
    current->view.completed_at=done;
    return BootRollbackSample{*current,*prior};
}
bool SdkBootConfirmation::mark_invalid(BootRollbackSample const& s,Tick not_before,Tick deadline) noexcept {
    const auto start=platform_monotonic_tick();
    if(!start||*start<not_before||*start>=deadline||!s.current.view.completed_at||
       *s.current.view.completed_at>not_before||journal_.historical(true)!=s.current.record)return false;
    const auto record=decode_selection_record(s.current.record);
    if(!record||!rollback_matches(s,BootValidation::pending,0,not_before))return false;
    auto const& r=record->receipt.request;
    NvsInstalledManifest installed;
    if(!installed.open_existing(true))return false;
    const auto source=installed.source();
    const auto prior=source.read(source.context,r.rollback.slot);
    const auto current=source.read(source.context,r.image.target);
    installed.close();
    if(!prior||!current||encode_installed_manifest(*prior)!=encode_installed_manifest(s.predecessor)||
       encode_installed_manifest(*current)!=encode_installed_manifest(record->receipt.manifest)||
       journal_.historical(true)!=s.current.record||!observer_.rollback_target(r,false))return false;
    const auto now=platform_monotonic_tick();
    if(!now||*now<*start||*now>=deadline)return false;
    // Deliberately non-rebooting API. Post-call readback must prove the
    // exact predecessor selected while the rejected candidate still runs.
    return esp_ota_mark_app_invalid_rollback()==ESP_OK;
}
ManifestCommit SdkBootConfirmation::retire_confirmed(BootConfirmationSample const& s,Tick not_before,Tick deadline) noexcept {
    using R=ManifestCommit;
    const auto start=platform_monotonic_tick();
    if(!start||*start<not_before||*start>=deadline||
       !retirement_matches(s,0,not_before)||journal_.historical(true)!=s.record)return R::refused;
    const auto record=decode_selection_record(s.record);
    if(!record)return R::refused;
    NvsInstalledManifest installed;
    if(!installed.open_existing(true))return R::refused;
    const auto source=installed.source();
    const auto manifest=source.read(source.context,s.view.running->slot);
    const auto candidate_manifest=source.read(source.context,record->receipt.request.image.target);
    installed.close();
    if(!manifest||!candidate_manifest||
       encode_installed_manifest(*candidate_manifest)!=encode_installed_manifest(record->receipt.manifest))return R::refused;
    const bool rolled_back=s.view.phase==OtaRecoveryPhase::predecessor_running;
    if(!rolled_back&&encode_installed_manifest(*manifest)!=encode_installed_manifest(record->receipt.manifest))return R::refused;
    if(rolled_back){
        auto const& m=manifest->manifest;
        if(m.image.target!=s.view.running->slot||m.image.digest!=s.view.running->digest||
           m.product!=policy_.product||m.image.layout!=policy_.layout||
           m.security_version<policy_.minimum_security_version||m.image.bytes>policy_.maximum_image_bytes||
           m.rollback.generation>=record->receipt.request.rollback.generation||sodium_init()<0||
           crypto_sign_verify_detached(manifest->signature.data(),encode_manifest(m).data(),ManifestBytes{}.size(),
               policy_.trusted_key.data())!=0)return R::refused;
    }
    const auto* running=esp_ota_get_running_partition();
    esp_ota_img_states_t state{};
    if(!running||esp_ota_get_boot_partition()!=running||esp_ota_get_app_partition_count()!=2||
       running->type!=ESP_PARTITION_TYPE_APP||
       running->subtype!=(s.view.running->slot==BootSlot::a?
           ESP_PARTITION_SUBTYPE_APP_OTA_0:ESP_PARTITION_SUBTYPE_APP_OTA_1)||
       esp_ota_get_state_partition(running,&state)!=ESP_OK||state!=ESP_OTA_IMG_VALID)return R::refused;
    const auto tick=platform_monotonic_tick();
    if(!tick||*tick<*start||*tick>=deadline)return R::refused;
    return journal_.retire_confirmed(s.record,rolled_back,*tick,deadline);
}
BootRetirementResult SdkBootConfirmation::retire(std::uint64_t domain,std::array<std::uint8_t,32> const& key,
    BootConfirmationAuthority authority,Tick duration,bool approval) noexcept {
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE || defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
    approval=false;
#endif
    // Keep the real owner linked in the isolated rollback-disabled
    // qualification. Its explicit approval guard rejects before mutation.
    if(!duration||!distinct_ota_archive_key(domain,key,policy_.trusted_key)||
       !authority.context||!authority.check)return BootRetirementResult::refused;
    NvsOtaArchiveSource source;
    SignedOtaArchive proof(domain,key,source.port(),authority);
    return owner_.retire(proof.port(),duration,approval);
}
BootRollbackResult SdkBootConfirmation::reject(BootRollbackAuthority authority,Tick duration,bool approval) noexcept {
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE || defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
    approval=false;
#endif
    return owner_.reject(authority,duration,approval);
}
BootConfirmationResult SdkBootConfirmation::confirm(BootConfirmationAuthority authority,Tick duration,bool approval) noexcept {
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE || defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
    approval=false;
#endif
    return owner_.confirm(authority,duration,approval);
}
}
#endif
