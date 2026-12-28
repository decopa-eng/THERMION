#include "sdk_boot_observation.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_flash.h"
#include "esp_efuse.h"
#include "esp_efuse_table.h"
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
// Require exactly one match for each supported subtype. Iterator next
// releases the old iterator on exhaustion; release a non-null duplicate.
esp_partition_t const* unique_partition(esp_partition_type_t type,esp_partition_subtype_t subtype) noexcept {
    auto it=esp_partition_find(type,subtype,nullptr);
    if(!it)return nullptr;
    const auto* p=esp_partition_get(it);
    it=esp_partition_next(it);
    if(it){esp_partition_iterator_release(it);return nullptr;}
    return p;
}
OtaRegion region(esp_partition_t const& p) noexcept {
    return {p.address,p.size,p.encrypted,p.readonly};
}
std::optional<OtaGeometry> geometry(esp_partition_t const* running,BootSlot slot) noexcept {
    const auto* a=unique_partition(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0);
    const auto* b=unique_partition(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_1);
    const auto* meta=unique_partition(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_OTA);
    if(!a||!b||!meta||esp_ota_get_app_partition_count()!=2||running!=(slot==BootSlot::a?a:b)||
       !esp_flash_default_chip||a->flash_chip!=esp_flash_default_chip||
       b->flash_chip!=a->flash_chip||meta->flash_chip!=a->flash_chip)return {};
    std::uint32_t configured{},physical{};
    if(esp_flash_get_size(a->flash_chip,&configured)!=ESP_OK||
       esp_flash_get_physical_size(a->flash_chip,&physical)!=ESP_OK||
       configured!=physical)return {};
    return OtaGeometry{configured,region(*a),region(*b),region(*meta)};
}
std::optional<BootHardwareState> hardware_state() noexcept {
    // ESP32-C3's public eFuse read API, not the deprecated flash-encryption
    // alias or the SDK's inline HAL header. Virtual eFuse values cannot
    // qualify actual hardware trust. No writes or irreversible operations.
#if CONFIG_IDF_TARGET_ESP32C3 && !defined(CONFIG_EFUSE_VIRTUAL) && !defined(CONFIG_EFUSE_VIRTUAL_KEEP_IN_FLASH)
    return BootHardwareState{esp_efuse_read_field_bit(ESP_EFUSE_SECURE_BOOT_EN),
        esp_efuse_is_flash_encryption_enabled()};
#else
    return {};
#endif
}
std::optional<BootValidation> state(esp_partition_t const* p) noexcept {
    esp_ota_img_states_t raw{};
    if(esp_ota_get_state_partition(p,&raw)!=ESP_OK)return {};
    switch(raw){
    case ESP_OTA_IMG_PENDING_VERIFY:return BootValidation::pending;
    case ESP_OTA_IMG_VALID:return BootValidation::confirmed;
    case ESP_OTA_IMG_INVALID:case ESP_OTA_IMG_ABORTED:return BootValidation::rejected;
    default:return {};
    }
}
}
esp_partition_t const* sdk_ota_staging_target(OtaLayoutPolicy const& policy,UpdateRequest const& r,bool candidate_selected) noexcept {
    if(!known_slot(r.rollback.slot)||!r.rollback.generation||!known_digest(r.rollback.digest)||
       r.rollback.digest==r.image.digest)return nullptr;
    const auto* running=esp_ota_get_running_partition();
    const auto security=hardware_state();
    if(!running||state(running)!=BootValidation::confirmed||
       !security||!security->secure_boot)return nullptr;
    const auto g=geometry(running,r.rollback.slot);
    if(!g||!ota_image_fits(policy,*g,r.rollback.slot,r.image))return nullptr;
    const auto* target=unique_partition(ESP_PARTITION_TYPE_APP,r.image.target==BootSlot::a?
        ESP_PARTITION_SUBTYPE_APP_OTA_0:ESP_PARTITION_SUBTYPE_APP_OTA_1);
    if(!target||target==running||target->flash_chip!=running->flash_chip||
       region(*target)!=(r.image.target==BootSlot::a?g->a:g->b))return nullptr;
    return esp_ota_get_boot_partition()==(candidate_selected?target:running)?target:nullptr;
}
std::optional<BootPartitionObservation> SdkBootObserver::sample(Tick maximum_duration,bool approval) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    measurement_.reset();evidence_.reset();geometry_.reset();
    if(terminal_||!approval||!maximum_duration||!matches_ota_layout(layout_,layout_.expected))return {};
    const auto before=platform_monotonic_tick(),deadline=platform_deadline(before,maximum_duration);
    if(!deadline||(last_tick_&&*before<*last_tick_)){terminal_=true;return {};}
    last_tick_=before;
    const auto* running=esp_ota_get_running_partition();
    if(!running||running->type!=ESP_PARTITION_TYPE_APP||!running->address||!running->size)return {};
    BootSlot slot;
    if(running->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0)slot=BootSlot::a;
    else if(running->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_1)slot=BootSlot::b;
    else return {}; // factory and extra slots not covered by this contract
    const auto initial_geometry=geometry(running,slot);
    if(!initial_geometry||!matches_ota_layout(layout_,*initial_geometry))return {};
    const auto hardware=hardware_state();
    const auto initial=state(running);
    if(!initial)return {};
    BootPartitionObservation m{slot,running->address,running->size,{},*initial,0,false,layout_.id,hardware};
    if(esp_partition_get_sha256(running,m.sdk_digest.data())!=ESP_OK||!known_digest(m.sdk_digest))return {};
    m.sdk_other_slot_rollback_possible=esp_ota_check_rollback_is_possible();
    m.sdk_running_selected=esp_ota_get_boot_partition()==running;
#if defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) && CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    m.sdk_rollback_enabled=true;
#endif
    // Application build policy is only a prerequisite. It does not prove
    // the deployed bootloader matches or the current image can roll back.
    const auto final=state(running);
    if(esp_ota_get_running_partition()!=running||final!=initial||geometry(running,slot)!=initial_geometry||
       hardware_state()!=hardware||(esp_ota_get_boot_partition()==running)!=m.sdk_running_selected)return {};
    const auto after=platform_monotonic_tick();
    if(!after||*after<*before){terminal_=true;return {};}
    last_tick_=after;
    if(*after>=*deadline)return {};
    m.observed_at=*after;
    // Separate independent authority; the raw SDK record alone can never
    // become a verified manifest identity or a confirmed application boot.
    const auto bound=bind_boot_observation(m,authority_);
    struct ReadContext {esp_partition_t const* partition;Tick floor;bool clock_failed{};};
    ReadContext readback{running,*after};
    const BootByteReader reader{&readback,
        [](void* p,std::size_t offset,std::span<std::uint8_t> out) noexcept {
            auto& r=*static_cast<ReadContext*>(p);
            return esp_partition_read(r.partition,offset,out.data(),out.size())==ESP_OK;
        },
        [](void* p) noexcept -> std::optional<Tick> {
            auto& r=*static_cast<ReadContext*>(p);
            const auto tick=platform_monotonic_tick();
            if(!tick||*tick<r.floor){r.clock_failed=true;return {};}
            r.floor=*tick;return tick;
        }};
    const bool bytes_match=bound&&hardware_consistent(m,bound->evidence,hardware_policy_)&&
        verify_boot_bytes(*bound,reader,*deadline);
    // Recheck the live metadata after the authority and potentially long
    // readback. Exclusive metadata/flash ownership remains a prerequisite.
    const bool stable=esp_ota_get_running_partition()==running&&state(running)==initial&&
       geometry(running,slot)==initial_geometry&&
       esp_ota_check_rollback_is_possible()==m.sdk_other_slot_rollback_possible&&hardware_state()==hardware&&
       (esp_ota_get_boot_partition()==running)==m.sdk_running_selected;
    const auto done=platform_monotonic_tick();
    if(readback.clock_failed||!done||*done<readback.floor){terminal_=true;return {};}
    last_tick_=done;
    if(*done>=*deadline||!stable)return {};
    measurement_=m;geometry_=initial_geometry;
    if(bytes_match)evidence_=bound->evidence;
    return measurement_;
}
esp_partition_t const* SdkBootObserver::rollback_target(UpdateRequest const& r,bool rejected) const noexcept {
    if(busy_||terminal_||!known_slot(r.image.target)||!known_slot(r.rollback.slot)||
       r.image.target==r.rollback.slot||r.image.layout!=layout_.id)return nullptr;
    const auto* running=esp_ota_get_running_partition();
    const auto security=hardware_state();
    esp_ota_img_states_t raw{};
    if(!running||!security||!security->secure_boot||
       (hardware_policy_.require_flash_encryption&&!security->flash_encryption)||
       esp_ota_get_state_partition(running,&raw)!=ESP_OK||
       raw!=(rejected?ESP_OTA_IMG_INVALID:ESP_OTA_IMG_PENDING_VERIFY))return nullptr;
    const auto g=geometry(running,r.image.target);
    if(!g||!matches_ota_layout(layout_,*g)||g->metadata.readonly||
       esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_FACTORY,nullptr))return nullptr;
    const auto* prior=unique_partition(ESP_PARTITION_TYPE_APP,r.rollback.slot==BootSlot::a?
        ESP_PARTITION_SUBTYPE_APP_OTA_0:ESP_PARTITION_SUBTYPE_APP_OTA_1);
    if(!prior||prior==running||prior->flash_chip!=running->flash_chip||
       region(*prior)!=(r.rollback.slot==BootSlot::a?g->a:g->b)||
       state(prior)!=BootValidation::confirmed||
       esp_ota_get_boot_partition()!=(rejected?prior:running)||
       (!rejected&&!esp_ota_check_rollback_is_possible()))return nullptr;
    return prior;
}
bool SdkBootObserver::inspect_target(VerifiedTransfer const& transfer) noexcept {
    if(busy_||terminal_||!inspection_duration_||!authority_.context||!authority_.read||
       !transfer.integrity||!transfer.compatibility||!transfer.authorization||
       !ota_image_fits(layout_,layout_.expected,transfer.rollback.slot,transfer.image))return false;
    const auto now=platform_monotonic_tick();
    const auto deadline=platform_deadline(transfer.observed_at,inspection_duration_);
    if(!now||!deadline||*now<transfer.observed_at||*now>=*deadline)return false;
    // Sample after actual signed-byte verification. Bound total elapsed
    // time from the verifier's original tick, not a restamped transfer.
    const auto measured=sample(*deadline-*now,true);
    const auto done=platform_monotonic_tick();
    if(!done||(last_tick_&&*done<*last_tick_)){
        terminal_=true;measurement_.reset();geometry_.reset();evidence_.reset();return false;
    }
    last_tick_=done;
    return measured&&geometry_&&evidence_&&*done>=measured->observed_at&&*done<*deadline&&
        matches_update_target(layout_,*geometry_,*measured,*evidence_,transfer,inspection_duration_);
}
OtaTargetInspectionPort SdkBootObserver::target_port() & noexcept {
    return {this,[](void* p,VerifiedTransfer const& transfer) noexcept {
        return static_cast<SdkBootObserver*>(p)->inspect_target(transfer);
    }};
}
BootEvidenceSource SdkBootObserver::source() & noexcept {
    return {this,[](void* p) noexcept -> std::optional<BootEvidence>{
        auto& self=*static_cast<SdkBootObserver*>(p);
        return self.busy_||self.terminal_?std::nullopt:self.evidence_;
    }};
}
}
#endif
