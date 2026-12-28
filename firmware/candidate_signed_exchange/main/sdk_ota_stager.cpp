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
            if(self.handle_||!self.request_||*self.request_!=r||!self.current_target()||
               !self.journal_.staging_consistent(r))return ManifestCommit::refused;
            return self.manifest_writer_.commit(r,m);
        }
    },{this,[](void* p,UpdateRequest const& r,FlashTicket t,Tick now) noexcept{
        const auto& source=static_cast<SdkOtaStager*>(p)->authority_;
        return source.context&&source.check&&source.check(source.context,r,t,now);
    },[](void*) noexcept{return platform_monotonic_tick();}}){}
bool SdkOtaStager::begin(UpdateRequest const& r) noexcept {
    if(target_||handle_||request_||!journal_.admit_staging(r))return false;
    const auto* p=sdk_ota_staging_target(layout_,r);
    if(!p||!journal_.staging_consistent(r))return false;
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
    if(!handle_||!current_target()||!journal_.staging_consistent(*request_))return false;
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
bool SdkOtaStager::revalidate(OtaStagedReceipt const& r,bool selected) noexcept {
    if(handle_||!request_||*request_!=r.request||!target_||
       sdk_ota_staging_target(layout_,r.request,selected)!=target_)return false;
    auto manifest_matches=[&]() noexcept {
        NvsInstalledManifest installed;
        if(!installed.open_existing(true))return false;
        const auto source=installed.source();
        const auto value=source.read(source.context,r.request.image.target);
        // Exact bytes of the already authenticated staged manifest.
        return value&&encode_installed_manifest(*value)==encode_installed_manifest(r.manifest);
    };
    const auto before=platform_monotonic_tick();
    if(!before||*before<r.completed_at||*before>=r.request.intent.expiry||!manifest_matches())return false;
    struct ReadContext {esp_partition_t const* partition;Tick floor;};
    ReadContext context{target_,*before};
    const BootByteReader reader{&context,
        [](void* p,std::size_t offset,std::span<std::uint8_t> out) noexcept {
            return esp_partition_read(static_cast<ReadContext*>(p)->partition,offset,out.data(),out.size())==ESP_OK;
        },[](void* p) noexcept -> std::optional<Tick>{
            auto& ctx=*static_cast<ReadContext*>(p);
            const auto tick=platform_monotonic_tick();
            if(!tick||*tick<ctx.floor)return {};
            ctx.floor=*tick;return tick;
        }};
    if(!verify_partition_bytes(r.request.image.bytes,target_->size,r.request.image.digest,*before,
        reader,r.request.intent.expiry)||!manifest_matches()||
        sdk_ota_staging_target(layout_,r.request,selected)!=target_)return false;
    const auto after=platform_monotonic_tick();
    return after&&*after>=context.floor&&*after<r.request.intent.expiry;
}
OtaSelectionResult SdkOtaStager::select(OtaSelectionAuthority authority,bool approval) noexcept {
#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    approval=false;
#endif
    return stager_.select({this,
        [](void* p,OtaStagedReceipt const& r) noexcept {
            return static_cast<SdkOtaStager*>(p)->revalidate(r,false);
        },
        [](void* p,OtaStagedReceipt const& r) noexcept {
            return static_cast<SdkOtaStager*>(p)->journal_.prepare(r);
        },
        [](void* p,OtaStagedReceipt const& r) noexcept {
            auto& self=*static_cast<SdkOtaStager*>(p);
            if(!self.journal_.consistent(r)||!self.current_target())return false;
            const auto now=platform_monotonic_tick();
            return now&&*now>=r.completed_at&&*now<r.request.intent.expiry&&
                esp_ota_set_boot_partition(self.target_)==ESP_OK;
        },
        [](void* p,OtaStagedReceipt const& r) noexcept {
            auto& self=*static_cast<SdkOtaStager*>(p);
            return self.journal_.consistent(r)&&self.revalidate(r,true)&&self.journal_.consistent(r);
        },
        [](void* p,OtaStagedReceipt const& r) noexcept {
            return static_cast<SdkOtaStager*>(p)->journal_.complete(r);
        }},authority,approval);
}
SelectionEvidencePort SdkOtaStager::selection_port() & noexcept {return stager_.selection_port();}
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
