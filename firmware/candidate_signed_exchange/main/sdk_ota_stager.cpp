#include "sdk_ota_stager.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
namespace thm::qualification {
using namespace candidate;
SdkOtaStager::SdkOtaStager(ConfiguredUpdateOwner& owner,ImageTrustPolicy policy,OtaLayoutPolicy layout,
    OtaStageAuthority authority) noexcept:layout_(layout),authority_(authority),manifest_writer_(policy),stager_(owner,policy,{this,
        [](void* p,UpdateRequest const& r) noexcept{return static_cast<SdkOtaStager*>(p)->begin(r);},
        [](void* p,std::span<std::uint8_t const> b) noexcept{return static_cast<SdkOtaStager*>(p)->write(b);},
        [](void* p) noexcept{return static_cast<SdkOtaStager*>(p)->finish();},
        [](void* p,std::size_t o,std::span<std::uint8_t> b) noexcept{return static_cast<SdkOtaStager*>(p)->read(o,b);},
        [](void* p) noexcept{return static_cast<SdkOtaStager*>(p)->abort();},
        [](void* p,UpdateRequest const& r,InstalledManifest const& m) noexcept{
            auto& self=*static_cast<SdkOtaStager*>(p);
            if(self.handle_||!self.request_||*self.request_!=r||!self.current_target())
                return ManifestCommit::refused;
            return self.manifest_writer_.commit(r,m);
        }
    },{this,[](void* p,UpdateRequest const& r,FlashTicket t,Tick now) noexcept{
        const auto& source=static_cast<SdkOtaStager*>(p)->authority_;
        return source.context&&source.check&&source.check(source.context,r,t,now);
    },[](void*) noexcept{return platform_monotonic_tick();}}){}
bool SdkOtaStager::begin(UpdateRequest const& r) noexcept {
    if(target_||handle_||request_)return false;
    const auto* p=sdk_ota_staging_target(layout_,r);
    if(!p)return false;
    target_=p;request_=r;
    esp_ota_handle_t h{};
    // Pinned SDK can allocate a handle before returning an erase error.
    // Keep nonzero output on failure for explicit abort.
    const auto result=esp_ota_begin(p,static_cast<std::size_t>(r.image.bytes),&h);
    if(result==ESP_OK||h)handle_=h;
    return result==ESP_OK;
}
bool SdkOtaStager::current_target() const noexcept {
    return request_&&target_&&sdk_ota_staging_target(layout_,*request_)==target_;
}
bool SdkOtaStager::write(std::span<std::uint8_t const> b) noexcept {
    return handle_&&current_target()&&!b.empty()&&esp_ota_write(*handle_,b.data(),b.size())==ESP_OK;
}
bool SdkOtaStager::finish() noexcept {
    if(!handle_||!current_target())return false;
    const auto h=*handle_;handle_.reset(); // SDK end frees regardless of result
    return esp_ota_end(h)==ESP_OK;
}
bool SdkOtaStager::read(std::size_t offset,std::span<std::uint8_t> b) noexcept {
    return !handle_&&current_target()&&!b.empty()&&offset<=request_->image.bytes&&
        b.size()<=request_->image.bytes-offset&&esp_partition_read(target_,offset,b.data(),b.size())==ESP_OK;
}
bool SdkOtaStager::abort() noexcept {
    if(!handle_)return true;
    if(esp_ota_abort(*handle_)!=ESP_OK)return false;
    handle_.reset();return true;
}
OtaStageResult SdkOtaStager::stage(UpdateRequest const& r,SignedImageView image,bool approval) noexcept {
    // A build with rollback disabled is never locally approved. Keep
    // the SDK adapter linkable for inspection, with no physical fixture.
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    approval=false;
#endif
    return stager_.stage(r,image,approval&&authority_.context&&authority_.check);
}
}
#endif
