#include "nvs_installed_manifest.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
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
