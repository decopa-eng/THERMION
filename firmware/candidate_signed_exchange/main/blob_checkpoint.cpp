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
CheckpointAnchor checkpoint_anchor(ProvisionCheckpoint const& p) noexcept {
    auto bytes=encode_checkpoint(p);
    CheckpointAnchor result{p.generation,{}};
    // Canonical SHA-256 commits root, scope, generation and epoch.
    for(std::size_t i=0;i<result.digest.size();++i)
        result.digest[i]=bytes[bytes.size()-result.digest.size()+i];
    return result;
}
std::optional<ProvisionCheckpoint> AnchoredCheckpoint::load_raw() noexcept {
    if(!data_.context||!data_.load||!data_.replace||!anchor_.context||!anchor_.load||!anchor_.advance||
       data_.context==anchor_.context)return {};
    auto saved=data_.load(data_.context);
    if(!saved||decode_checkpoint(encode_checkpoint(*saved))!=saved)return {};
    if(anchor_.load(anchor_.context)!=checkpoint_anchor(*saved))return {};
    return saved;
}
std::optional<ProvisionCheckpoint> AnchoredCheckpoint::load() noexcept {
    if(busy_||retired_)return {};
    Busy busy(busy_);
    auto saved=load_raw();if(!saved)retired_=true;
    return saved;
}
bool AnchoredCheckpoint::replace(ProvisionCheckpoint old,ProvisionCheckpoint next) noexcept {
    if(busy_||retired_)return false;
    Busy busy(busy_);
    if(old.root!=next.root||old.scope!=next.scope||
       old.generation==std::numeric_limits<std::uint64_t>::max()||next.generation!=old.generation+1||
       decode_checkpoint(encode_checkpoint(next))!=next)return false;
    if(load_raw()!=old){retired_=true;return false;}
    const auto before=checkpoint_anchor(old),after=checkpoint_anchor(next);
    // Anchor FIRST. Never acknowledge a blob transition until both providers
    // confirm the exact same new record. No compensating decrement.
    if(!anchor_.advance(anchor_.context,before,after)||anchor_.load(anchor_.context)!=after||
       !data_.replace(data_.context,old,next)||load_raw()!=next){retired_=true;return false;}
    return true;
}
ProvisionCheckpointPort AnchoredCheckpoint::port() & noexcept {
    return {this,[](void* p) noexcept{return static_cast<AnchoredCheckpoint*>(p)->load();},
        [](void* p,ProvisionCheckpoint const& old,ProvisionCheckpoint const& next) noexcept{
            return static_cast<AnchoredCheckpoint*>(p)->replace(old,next);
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
