#include "peer_provision.hpp"
#include <sodium.h>
#include <limits>
#include <algorithm>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
constexpr std::array<std::uint8_t,16> provision_domain{'T','H','M','-','P','R','O','V','I','S','I','O','N','-','V','1'};
}
ProvisionBytes encode_peer_provision(AuthKey const& scope,PeerProvision const& p) noexcept {
    ProvisionBytes out{};std::size_t i{};
    auto bytes=[&](auto const& v){for(auto b:v)out[i++]=b;};
    auto u64=[&](std::uint64_t v){for(unsigned shift=64;shift;){shift-=8;out[i++]=static_cast<std::uint8_t>(v>>shift);}};
    auto const& c=p.credential;
    bytes(provision_domain);bytes(scope);u64(c.generation);bytes(c.key);bytes(c.epoch);bytes(p.server_pin);
    u64(c.network.link);u64(c.network.address);u64(c.session);u64(c.expiry);
    out[i++]=static_cast<std::uint8_t>(c.lane);out[i++]=static_cast<std::uint8_t>(c.status);out[i++]=static_cast<std::uint8_t>(c.stop);
    return out;
}
namespace {
constexpr std::array<std::uint8_t,8> checkpoint_magic{'T','H','M','C','P','0','0','1'};
constexpr std::size_t checkpoint_payload=112;
void write_checkpoint_payload(std::span<std::uint8_t,checkpoint_payload> out,ProvisionCheckpoint const& p) noexcept {
    std::size_t i{};
    auto append=[&](auto const& v){for(auto b:v)out[i++]=b;};
    append(checkpoint_magic);append(p.root);append(p.scope);
    for(unsigned shift=64;shift;){shift-=8;out[i++]=static_cast<std::uint8_t>(p.generation>>shift);}
    append(p.last_epoch);
}
}
bool valid_checkpoint(ProvisionCheckpoint const& p) noexcept {
    return nonzero_auth_bytes(p.scope)&&crypto_core_ed25519_is_valid_point(p.root.data())==1&&
        (p.generation||!nonzero_auth_bytes(p.last_epoch));
}
CheckpointBytes encode_checkpoint(ProvisionCheckpoint const& p) noexcept {
    CheckpointBytes out{};
    write_checkpoint_payload(std::span(out).first<checkpoint_payload>(),p);
    static_assert(checkpoint_payload+crypto_hash_sha256_BYTES==CheckpointBytes{}.size());
    crypto_hash_sha256(out.data()+checkpoint_payload,out.data(),checkpoint_payload);
    return out;
}
AuthKey checkpoint_digest(ProvisionCheckpoint const& p) noexcept {
    std::array<std::uint8_t,checkpoint_payload> payload{};
    write_checkpoint_payload(payload,p);
    AuthKey digest{};
    static_assert(crypto_hash_sha256_BYTES==AuthKey{}.size());
    crypto_hash_sha256(digest.data(),payload.data(),payload.size());
    return digest;
}
std::optional<ProvisionCheckpoint> decode_checkpoint(std::span<std::uint8_t const> data) noexcept {
    if(data.size()!=CheckpointBytes{}.size())return {};
    for(std::size_t i=0;i<checkpoint_magic.size();++i)if(data[i]!=checkpoint_magic[i])return {};
    std::array<std::uint8_t,crypto_hash_sha256_BYTES> digest{};
    crypto_hash_sha256(digest.data(),data.data(),checkpoint_payload);
    if(sodium_memcmp(digest.data(),data.data()+checkpoint_payload,digest.size())!=0)return {};
    ProvisionCheckpoint out{};std::size_t i=checkpoint_magic.size();
    auto read=[&](auto& v){for(auto& b:v)b=data[i++];};
    read(out.root);read(out.scope);
    for(unsigned j=0;j<8;++j)out.generation=(out.generation<<8U)|data[i++];
    read(out.last_epoch);
    if(!valid_checkpoint(out))return {};
    return out;
}
PeerProvisionOwner::PeerProvisionOwner(AuthKey root,AuthKey scope) noexcept:checkpoint_{root,scope,0,{}}{
    retired_=sodium_init()<0||!valid_checkpoint(checkpoint_);
}
PeerProvisionOwner::PeerProvisionOwner(AuthKey root,AuthKey scope,ProvisionCheckpointPort journal) noexcept:
    PeerProvisionOwner(root,scope){
    journaled_=true;journal_=journal;
    if(retired_||!journal_.context||!journal_.load||!journal_.replace){retire();return;}
    Busy busy(busy_);
    auto saved=journal_.load(journal_.context);
    if(!saved||saved->root!=checkpoint_.root||saved->scope!=checkpoint_.scope||
       (!saved->generation&&nonzero_auth_bytes(saved->last_epoch))){retire();return;}
    checkpoint_=*saved;
    // A restart always starts with no active authorization.
}
void PeerProvisionOwner::retire() noexcept {retired_=true;active_.reset();}
bool PeerProvisionOwner::advance(ProvisionCheckpoint const& next) noexcept {
    // The checkpoint is the only copy of the trust identity. Never let a
    // transition change that identity, including in the volatile fixture.
    if(next.root!=checkpoint_.root||next.scope!=checkpoint_.scope||
       checkpoint_.generation==std::numeric_limits<std::uint64_t>::max()||
       next.generation!=checkpoint_.generation+1){retire();return false;}
    if(journaled_){
        // No volatile fallback. Hide active record during the callback.
        if(!journal_.replace(journal_.context,checkpoint_,next)){retire();return false;}
        auto stored=journal_.load(journal_.context);
        if(stored!=next){retire();return false;}
    }
    checkpoint_=next;return true;
}
bool PeerProvisionOwner::tick(std::optional<NetworkTick> now) noexcept {
    if(busy_)return false;
    Busy busy(busy_);return observe(now);
}
bool PeerProvisionOwner::consistent() noexcept {
    if(retired_)return false;
    if(journaled_&&journal_.load(journal_.context)!=checkpoint_){retire();return false;}
    return true;
}
bool PeerProvisionOwner::observe(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    if(!now||(last_&&*now<*last_)){retire();return false;}
    last_=now;
    if(!consistent())return false;
    if(active_&&*now>=active_->credential.expiry)active_.reset();
    return true;
}
bool PeerProvisionOwner::install(PeerProvision p,AuthSignature signature,std::uint64_t expected,
    std::optional<NetworkTick> now,bool local) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    if(!observe(now)||!local||expected!=checkpoint_.generation||checkpoint_.generation==std::numeric_limits<std::uint64_t>::max())return false;
    auto const& c=p.credential;
    if(c.generation!=checkpoint_.generation+1||!nonzero_auth_bytes(c.epoch)||!c.network.link||!c.network.address||
       !c.session||c.expiry<=*now||c.lane!=TransportLane::http||(!c.status&&!c.stop)||
       c.key==checkpoint_.root||p.server_pin==checkpoint_.root||c.key==p.server_pin||
       crypto_core_ed25519_is_valid_point(c.key.data())!=1||
       crypto_core_ed25519_is_valid_point(p.server_pin.data())!=1||
       checkpoint_.last_epoch==c.epoch)return false;
    auto bytes=encode_peer_provision(checkpoint_.scope,p);
    if(crypto_core_ed25519_is_valid_point(signature.data())!=1||
       crypto_sign_verify_detached(signature.data(),bytes.data(),static_cast<unsigned long long>(bytes.size()),checkpoint_.root.data())!=0)return false;
    auto next=checkpoint_;next.generation=c.generation;next.last_epoch=c.epoch;
    if(!advance(next))return false;
    issued_operation_=client_operation_=server_operation_=0;active_=p;return true;
}
bool PeerProvisionOwner::install_package(std::span<std::uint8_t const> data,std::uint64_t expected,
    std::optional<NetworkTick> now,bool local) noexcept {
    if(busy_||retired_||!local||data.size()!=ProvisionPackageBytes{}.size())return false;
    // Fixed lengths are checked before reading; reject noncanonical booleans
    // rather than normalizing them before signature verification.
    if(!std::equal(provision_domain.begin(),provision_domain.end(),data.begin())||
       !std::equal(checkpoint_.scope.begin(),checkpoint_.scope.end(),
                   data.begin()+provision_domain.size()))return false;
    std::size_t i=provision_domain.size()+checkpoint_.scope.size();
    PeerProvision p{};AuthSignature signature{};
    auto read=[&](auto& v){for(auto& byte:v)byte=data[i++];};
    auto u64=[&](){std::uint64_t value{};for(unsigned j=0;j<8;++j)value=(value<<8U)|data[i++];return value;};
    auto& credential=p.credential;
    credential.generation=u64();read(credential.key);read(credential.epoch);read(p.server_pin);
    credential.network.link=u64();credential.network.address=u64();credential.session=u64();credential.expiry=u64();
    const auto lane=data[i++],status=data[i++],stop=data[i++];
    if(lane!=static_cast<std::uint8_t>(TransportLane::http)||status>1||stop>1)return false;
    credential.lane=TransportLane::http;credential.status=status==1;credential.stop=stop==1;
    if(i!=ProvisionBytes{}.size())return false;
    read(signature);
    if(i!=data.size())return false;
    // Both snapshots are complete before install invokes the journal.
    // The existing typed path verifies the same canonical signed bytes.
    return install(p,signature,expected,now,local);
}
bool PeerProvisionOwner::revoke(std::uint64_t expected,std::optional<NetworkTick> now,bool local) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    if(!observe(now)||!local||expected!=checkpoint_.generation)return false;
    active_.reset();
    if(checkpoint_.generation==std::numeric_limits<std::uint64_t>::max()){retire();return true;}
    auto next=checkpoint_;++next.generation;
    return advance(next);
}
std::optional<ApiRequest> PeerProvisionOwner::issue_local_request(ApiOperation operation,std::uint64_t mode_generation,
    NetworkTick expiry,std::optional<NetworkTick> now,bool local_approval) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!observe(now)||!active_||!local_approval)return {};
    auto const& c=active_->credential;
    if(expiry<=*now||expiry>c.expiry||
       !((operation==ApiOperation::status&&c.status&&!mode_generation)||
         (operation==ApiOperation::stop&&c.stop&&mode_generation)))return {};
    // Bound peers can also consume externally assigned operations. Never
    // issue a number already burned in either role, even without dispatch.
    const auto floor=std::max({issued_operation_,client_operation_,server_operation_});
    if(floor==std::numeric_limits<std::uint64_t>::max())return {};
    issued_operation_=floor+1;
    // The caller must still reserve the matching server token and satisfy
    // client/server cryptographic, TTL, live authority and mode checks.
    return ApiRequest{{c.lane,c.network,c.session,issued_operation_},operation,mode_generation,expiry};
}
std::optional<IssuedLocalRequest> PeerProvisionOwner::issue_bound_request(ApiOperation operation,
    std::uint64_t mode_generation,NetworkTick expiry,std::optional<NetworkTick> now,bool local_approval) noexcept {
    auto request=issue_local_request(operation,mode_generation,expiry,now,local_approval);
    // No callback or mutation between issuance and snapshot.
    if(!request||!active_)return {};
    return IssuedLocalRequest(this,active_->credential.generation,active_->credential.epoch,*request);
}
bool PeerProvisionOwner::matches_issued(IssuedLocalRequest const& request) const noexcept {
    return !busy_&&!retired_&&active_&&request.owner_==this&&
        request.generation_==active_->credential.generation&&request.epoch_==active_->credential.epoch&&
        request.request_.token.operation&&request.request_.token.operation<=issued_operation_;
}
bool PeerProvisionOwner::operation_available(ApiCredential const& credential,std::uint64_t operation,bool client) const noexcept {
    return !busy_&&!retired_&&active_&&active_->credential==credential&&
        operation>(client?client_operation_:server_operation_);
}
bool PeerProvisionOwner::consume_operation(ApiCredential const& credential,std::uint64_t operation,bool client) noexcept {
    if(!operation_available(credential,operation,client))return false;
    (client?client_operation_:server_operation_)=operation;
    return true;
}
bool PeerProvisionOwner::accepted_operation_current(ApiCredential const& credential,std::uint64_t operation) const noexcept {
    return !busy_&&!retired_&&active_&&active_->credential==credential&&
        operation&&operation==server_operation_;
}
bool PeerProvisionOwner::signed_operation_current(ApiCredential const& credential,std::uint64_t operation) const noexcept {
    return !busy_&&!retired_&&active_&&active_->credential==credential&&
        operation&&operation==client_operation_;
}
std::optional<ApiCredential> PeerProvisionOwner::checked_at(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!observe(now)||!active_)return {};
    return active_->credential;
}
CredentialPort PeerProvisionOwner::checked_port() & noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto& self=*const_cast<PeerProvisionOwner*>(static_cast<PeerProvisionOwner const*>(p));
        if(self.busy_||self.retired_||!self.active_)return {};
        Busy busy(self.busy_);
        if(!self.consistent())return {};
        return self.active_->credential;
    }};
}
CredentialPort PeerProvisionOwner::port() const & noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& self=*static_cast<PeerProvisionOwner const*>(p);
        if(self.busy_||self.retired_||!self.active_)return {};
        return self.active_->credential;
    }};
}
}
