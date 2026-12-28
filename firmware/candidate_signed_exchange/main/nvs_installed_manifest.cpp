#include "nvs_installed_manifest.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
namespace {
constexpr char partition[]="thm_local",space[]="boot_manifest";
const char* slot_key(BootSlot slot) noexcept {return slot==BootSlot::a?"slot_a":"slot_b";}
struct Snapshot {
    bool available{};
    std::optional<InstalledManifestBytes> bytes{};
    bool operator==(Snapshot const&) const noexcept=default;
};
Snapshot snapshot(nvs_handle_t h,BootSlot slot) noexcept {
    InstalledManifestBytes bytes{};
    std::size_t size=bytes.size();
    const auto result=nvs_get_blob(h,slot_key(slot),bytes.data(),&size);
    if(result==ESP_ERR_NVS_NOT_FOUND)return {true,{}};
    if(result!=ESP_OK||size!=bytes.size())return {};
    return {true,bytes};
}
bool authentic(InstalledManifest const& stored,ImageTrustPolicy const& p) noexcept {
    const auto& m=stored.manifest;
    return known_digest(p.trusted_key)&&p.product&&p.layout&&p.minimum_security_version&&p.maximum_image_bytes&&
        m.product==p.product&&m.image.layout==p.layout&&m.security_version>=p.minimum_security_version&&
        m.image.bytes&&m.image.bytes<=p.maximum_image_bytes&&sodium_init()>=0&&
        crypto_sign_verify_detached(stored.signature.data(),encode_manifest(m).data(),
            ManifestBytes{}.size(),p.trusted_key.data())==0;
}
}
ManifestCommit NvsManifestWriter::commit(UpdateRequest const& r,InstalledManifest const& next) noexcept {
    using R=ManifestCommit;
    if(attempted_||busy_||!known_slot(r.rollback.slot)||!known_slot(r.image.target)||
       r.rollback.slot==r.image.target||!r.rollback.generation||
       r.image!=next.manifest.image||r.rollback!=next.manifest.rollback)return R::refused;
    Busy guard(busy_);attempted_=true;
    const auto encoded=encode_installed_manifest(next);
    if(!decode_installed_manifest(encoded,r.image.target)||!authentic(next,policy_))return R::refused;
    nvs_handle_t ro{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return R::refused;
    const auto running=snapshot(ro,r.rollback.slot),target=snapshot(ro,r.image.target);
    nvs_close(ro);
    if(!running.available||!running.bytes||!target.available)return R::refused;
    const auto prior=decode_installed_manifest(*running.bytes,r.rollback.slot);
    if(!prior||prior->manifest.image.digest!=r.rollback.digest||
       prior->manifest.rollback.generation>=r.rollback.generation||!authentic(*prior,policy_))return R::refused;
    // A stale or corrupt inactive manifest is not an authority; only its
    // exact observed bytes are used for the exclusive compare-before-write.
    nvs_handle_t rw{};
    if(nvs_open_from_partition(partition,space,NVS_READWRITE,&rw)!=ESP_OK||!rw)return R::refused;
    struct Close {nvs_handle_t h;~Close(){if(h)nvs_close(h);}} close{rw};
    if(snapshot(rw,r.rollback.slot)!=running||snapshot(rw,r.image.target)!=target)return R::refused;
    const bool needs_write=target.bytes!=encoded;
    const auto failure=needs_write?R::unknown:R::refused;
    if(needs_write&&(nvs_set_blob(rw,slot_key(r.image.target),encoded.data(),encoded.size())!=ESP_OK||
       nvs_commit(rw)!=ESP_OK))return R::unknown;
    const Snapshot desired{true,encoded};
    if(snapshot(rw,r.image.target)!=desired||snapshot(rw,r.rollback.slot)!=running)return failure;
    // Reopen even on the idempotent path. No staging receipt may be
    // published on a cached or changed running/inactive manifest pair.
    nvs_close(rw);close.h=0;
    ro=0;
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return failure;
    close.h=ro;
    return snapshot(ro,r.image.target)==desired&&snapshot(ro,r.rollback.slot)==running?
        R::committed:failure;
}
NvsInstalledManifest::~NvsInstalledManifest(){close();}
bool NvsInstalledManifest::open_existing(bool approval) noexcept {
    if(busy_||attempted_||!approval)return false;
    Busy busy(busy_);attempted_=true;
    nvs_handle_t h{};
    if(nvs_open_from_partition("thm_local","boot_manifest",NVS_READONLY,&h)!=ESP_OK||!h)return false;
    handle_=h;return true;
}
std::optional<InstalledManifest> NvsInstalledManifest::read(BootSlot slot) noexcept {
    if(busy_||!handle_||!known_slot(slot))return {};
    Busy busy(busy_);
    InstalledManifestBytes bytes{};
    std::size_t size=bytes.size();
    const char* key=slot==BootSlot::a?"slot_a":"slot_b";
    if(nvs_get_blob(handle_,key,bytes.data(),&size)!=ESP_OK||size!=bytes.size())return {};
    return decode_installed_manifest(bytes,slot);
}
InstalledManifestSource NvsInstalledManifest::source() & noexcept {
    return {this,[](void* p,BootSlot slot) noexcept {
        return static_cast<NvsInstalledManifest*>(p)->read(slot);
    }};
}
void NvsInstalledManifest::close() noexcept {
    if(busy_)return;
    Busy busy(busy_);attempted_=true;
    if(handle_){nvs_close(handle_);handle_=0;}
}
}
#endif
