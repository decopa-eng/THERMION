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
    if(!valid_checkpoint(next))return false;
    auto bytes=encode_checkpoint(next);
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
bool AnchoredCheckpoint::providers_valid() const noexcept {
    return data_.context&&data_.load&&data_.replace&&anchor_.context&&anchor_.load&&anchor_.advance&&
           data_.context!=anchor_.context;
}
bool AnchoredCheckpoint::matches(ProvisionCheckpoint const& expected,CheckpointAnchor const& digest) noexcept {
    // The caller has validated the exact value snapshot and derived its
    // canonical digest. Equality cannot admit different typed data.
    // Both live providers are still read, in data-then-anchor order.
    return data_.load(data_.context)==expected&&anchor_.load(anchor_.context)==digest;
}
std::optional<ProvisionCheckpoint> AnchoredCheckpoint::load_raw() noexcept {
    if(!providers_valid())return {};
    auto saved=data_.load(data_.context);
    if(!saved||!valid_checkpoint(*saved))return {};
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
       !valid_checkpoint(next))return false;
    if(!providers_valid()||!valid_checkpoint(old)){retired_=true;return false;}
    const auto before=checkpoint_anchor(old),after=checkpoint_anchor(next);
    if(!matches(old,before)){retired_=true;return false;}
    // Anchor FIRST. Never acknowledge a blob transition until both providers
    // confirm the exact same new record. No compensating decrement.
    // Reuse only these two locally derived digests within this call.
    if(!anchor_.advance(anchor_.context,before,after)||anchor_.load(anchor_.context)!=after||
       !data_.replace(data_.context,old,next)||!matches(next,after)){retired_=true;return false;}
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
