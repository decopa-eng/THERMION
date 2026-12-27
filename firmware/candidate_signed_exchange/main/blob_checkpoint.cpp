#include "blob_checkpoint.hpp"
#include <limits>
#include <algorithm>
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
    // Canonical SHA-256 commits root, scope, generation and epoch.
    return {p.generation,checkpoint_digest(p)};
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
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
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
NvsProvisionJournal::~NvsProvisionJournal(){close();}
void NvsProvisionJournal::close_raw() noexcept {
    joint_.reset();data_.reset();
    if(handle_){nvs_close(handle_);handle_=0;}
}
void NvsProvisionJournal::close() noexcept {
    if(busy_)return;
    Busy busy(busy_);
    attempted_=true;close_raw();
}
bool NvsProvisionJournal::open_existing(std::string_view partition,std::string_view name_space,
    candidate::AuthKey root,candidate::AuthKey scope,CheckpointAnchorPort anchor) noexcept {
    if(busy_||attempted_)return false;
    Busy busy(busy_);attempted_=true;
    // Copy caller input before invoking any provider. ESP partition labels
    // and NVS namespace names are limited to 15 characters here.
    const auto valid_name=[](std::string_view name){
        return !name.empty()&&name.size()<=15&&name.find('\0')==std::string_view::npos;
    };
    if(!valid_name(partition)||!valid_name(name_space)||
       !anchor.context||!anchor.load||!anchor.advance||anchor.context==this||
       !valid_checkpoint(ProvisionCheckpoint{root,scope,0,{}}))return false;
    std::array<char,16> part{},space{};
    std::copy(partition.begin(),partition.end(),part.begin());
    std::copy(name_space.begin(),name_space.end(),space.begin());
    nvs_handle_t read_only{};
    if(nvs_open_from_partition(part.data(),space.data(),NVS_READONLY,&read_only)!=ESP_OK||!read_only)return false;
    std::optional<ProvisionCheckpoint> expected;
    {
        NvsCheckpoint data(read_only);
        AnchoredCheckpoint check(data.test_port(),anchor);
        auto port=check.port();
        expected=port.load(port.context);
    }
    nvs_close(read_only);
    if(!expected||expected->root!=root||expected->scope!=scope)return false;
    // Read/write open cannot create a namespace under the exclusive
    // existing-namespace contract. Revalidate the exact admitted record
    // against the independent anchor before exposing the writable port.
    nvs_handle_t writable{};
    if(nvs_open_from_partition(part.data(),space.data(),NVS_READWRITE,&writable)!=ESP_OK||!writable)return false;
    handle_=writable;
    data_.emplace(handle_);
    joint_.emplace(data_->test_port(),anchor);
    auto port=joint_->port();
    if(port.load(port.context)!=expected){close_raw();return false;}
    return true;
}
std::optional<ProvisionCheckpoint> NvsProvisionJournal::load() noexcept {
    if(busy_||!joint_)return {};
    Busy busy(busy_);
    auto port=joint_->port();auto value=port.load(port.context);
    if(!value)close_raw();
    return value;
}
bool NvsProvisionJournal::replace(ProvisionCheckpoint old,ProvisionCheckpoint next) noexcept {
    if(busy_||!joint_)return false;
    Busy busy(busy_);
    auto port=joint_->port();
    if(!port.replace(port.context,old,next)){close_raw();return false;}
    return true;
}
ProvisionCheckpointPort NvsProvisionJournal::port() & noexcept {
    // Stable outer context: already-issued ports deny after close even
    // though the inner adapters have been destroyed.
    return {this,[](void* p) noexcept{return static_cast<NvsProvisionJournal*>(p)->load();},
        [](void* p,ProvisionCheckpoint const& old,ProvisionCheckpoint const& next) noexcept{
            return static_cast<NvsProvisionJournal*>(p)->replace(old,next);
        }};
}
NvsProvisionAuthority::~NvsProvisionAuthority(){close();}
bool NvsProvisionAuthority::open_existing(std::string_view partition,std::string_view name_space,
    candidate::AuthKey root,candidate::AuthKey scope,CheckpointAnchorPort anchor,
    std::optional<candidate::NetworkTick> now) noexcept {
    if(busy_||attempted_||closed_)return false;
    Busy busy(busy_);attempted_=true;
    if(!now||!journal_.open_existing(partition,name_space,root,scope,anchor)){
        closed_=true;return false;
    }
    owner_.emplace(root,scope,journal_.port());
    if(!owner_->tick(now)){
        owner_->retire();journal_.close();closed_=true;return false;
    }
    return true;
}
PeerProvisionOwner* NvsProvisionAuthority::authority() & noexcept {
    if(busy_||closed_||!owner_||owner_->busy_||owner_->retired_)return nullptr;
    return &*owner_;
}
std::optional<std::uint64_t> NvsProvisionAuthority::checkpoint_generation(
    std::optional<candidate::NetworkTick> now) noexcept {
    auto* owner=authority();
    if(!owner)return {};
    Busy busy(busy_);
    if(!owner->tick(now)){
        closed_=true;journal_.close();return {};
    }
    return owner->checkpoint_.generation;
}
void NvsProvisionAuthority::close() noexcept {
    if(busy_||(owner_&&owner_->busy_))return;
    Busy busy(busy_);
    closed_=true;
    // Revoke local access before releasing storage. Keep the owner alive
    // so existing peer references can observe terminal denial safely.
    if(owner_)owner_->retire();
    journal_.close();
}
#endif
}
