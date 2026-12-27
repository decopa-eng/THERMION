#include "blob_checkpoint.hpp"
#include <limits>
namespace thm::qualification {
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
std::optional<ProvisionCheckpoint> BlobCheckpoint::load_raw() noexcept {
    CheckpointBytes bytes{};std::size_t size=bytes.size();
    if(!backend_.context||!backend_.read||!backend_.stage||!backend_.commit||
       !backend_.read(backend_.context,bytes,size)||size!=bytes.size())return {};
    return decode_checkpoint(bytes);
}
std::optional<ProvisionCheckpoint> BlobCheckpoint::load() noexcept {
    if(busy_||retired_)return {};
    Busy busy(busy_);
    auto value=load_raw();
    if(!value)retired_=true;
    return value;
}
bool BlobCheckpoint::replace(ProvisionCheckpoint old,ProvisionCheckpoint next) noexcept {
    if(busy_||retired_)return false;
    Busy busy(busy_);
    if(old.root!=next.root||old.scope!=next.scope||
       old.generation==std::numeric_limits<std::uint64_t>::max()||
       next.generation!=old.generation+1)return false;
    if(load_raw()!=old){retired_=true;return false;}
    auto bytes=encode_checkpoint(next);
    if(decode_checkpoint(bytes)!=next)return false;
    if(!backend_.stage(backend_.context,bytes)||!backend_.commit(backend_.context)||
       load_raw()!=next){retired_=true;return false;}
    return true;
}
ProvisionCheckpointPort BlobCheckpoint::test_port() & noexcept {
    return {this,[](void* p) noexcept{return static_cast<BlobCheckpoint*>(p)->load();},
        [](void* p,ProvisionCheckpoint const& old,ProvisionCheckpoint const& next) noexcept{
            return static_cast<BlobCheckpoint*>(p)->replace(old,next);
        }};
}
#ifdef ESP_PLATFORM
NvsCheckpoint::NvsCheckpoint(nvs_handle_t handle) noexcept:
    handle_(handle),blob_({this,
    [](void* p,CheckpointBytes& out,std::size_t& size) noexcept{
        auto& self=*static_cast<NvsCheckpoint*>(p);
        return self.handle_&&nvs_get_blob(self.handle_,"peer_cp",out.data(),&size)==ESP_OK;
    },
    [](void* p,CheckpointBytes const& data) noexcept{
        auto& self=*static_cast<NvsCheckpoint*>(p);
        return self.handle_&&nvs_set_blob(self.handle_,"peer_cp",data.data(),data.size())==ESP_OK;
    },
    [](void* p) noexcept{
        auto& self=*static_cast<NvsCheckpoint*>(p);
        return self.handle_&&nvs_commit(self.handle_)==ESP_OK;
    }}){}
#endif
}
