#include "sdk_boot_observation.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
#include "esp_ota_ops.h"
#include "esp_partition.h"
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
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
std::optional<BootPartitionObservation> SdkBootObserver::sample(Tick maximum_duration,bool approval) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    measurement_.reset();evidence_.reset();
    if(terminal_||!approval||!maximum_duration)return {};
    const auto before=platform_monotonic_tick(),deadline=platform_deadline(before,maximum_duration);
    if(!deadline||(last_tick_&&*before<*last_tick_)){terminal_=true;return {};}
    const auto* running=esp_ota_get_running_partition();
    if(!running||running->type!=ESP_PARTITION_TYPE_APP||!running->address||!running->size)return {};
    BootSlot slot;
    if(running->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0)slot=BootSlot::a;
    else if(running->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_1)slot=BootSlot::b;
    else return {}; // factory and extra slots not covered by this contract
    const auto initial=state(running);
    if(!initial)return {};
    BootPartitionObservation m{slot,running->address,running->size,{},*initial,0,false};
    if(esp_partition_get_sha256(running,m.sdk_digest.data())!=ESP_OK||!known_digest(m.sdk_digest))return {};
    m.sdk_rollback_possible=esp_ota_check_rollback_is_possible();
    const auto final=state(running);
    if(esp_ota_get_running_partition()!=running||final!=initial)return {};
    const auto after=platform_monotonic_tick();
    if(!after||*after<*before){terminal_=true;return {};}
    last_tick_=after;
    if(*after>=*deadline)return {};
    m.observed_at=*after;
    // Separate independent authority; the raw SDK record alone can never
    // become a verified manifest identity or a confirmed application boot.
    const auto bound=bind_boot_observation(m,authority_);
    const auto done=platform_monotonic_tick();
    if(!done||*done<*after){terminal_=true;return {};}
    last_tick_=done;
    if(*done>=*deadline)return {};
    measurement_=m;evidence_=bound;
    return measurement_;
}
BootEvidenceSource SdkBootObserver::source() & noexcept {
    return {this,[](void* p) noexcept -> std::optional<BootEvidence>{
        auto& self=*static_cast<SdkBootObserver*>(p);
        return self.busy_||self.terminal_?std::nullopt:self.evidence_;
    }};
}
}
#endif
