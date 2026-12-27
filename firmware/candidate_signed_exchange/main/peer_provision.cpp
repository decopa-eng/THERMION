#include "peer_provision.hpp"
#include <sodium.h>
#include <limits>
namespace thm::qualification {
using namespace candidate;
ProvisionBytes encode_peer_provision(AuthKey const& scope,PeerProvision const& p) noexcept {
    ProvisionBytes out{};std::size_t i{};
    constexpr std::array<std::uint8_t,16> domain{'T','H','M','-','P','R','O','V','I','S','I','O','N','-','V','1'};
    auto bytes=[&](auto const& v){for(auto b:v)out[i++]=b;};
    auto u64=[&](std::uint64_t v){for(unsigned shift=64;shift;){shift-=8;out[i++]=static_cast<std::uint8_t>(v>>shift);}};
    auto const& c=p.credential;
    bytes(domain);bytes(scope);u64(c.generation);bytes(c.key);bytes(c.epoch);bytes(p.server_pin);
    u64(c.network.link);u64(c.network.address);u64(c.session);u64(c.expiry);
    out[i++]=static_cast<std::uint8_t>(c.lane);out[i++]=static_cast<std::uint8_t>(c.status);out[i++]=static_cast<std::uint8_t>(c.stop);
    return out;
}
PeerProvisionOwner::PeerProvisionOwner(AuthKey root,AuthKey scope) noexcept:root_(root),scope_(scope){
    retired_=sodium_init()<0||crypto_core_ed25519_is_valid_point(root_.data())!=1||!nonzero_auth_bytes(scope_);
}
bool PeerProvisionOwner::observe(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    if(!now||(last_&&*now<*last_)){retired_=true;active_.reset();return false;}
    last_=now;
    if(active_&&*now>=active_->credential.expiry)active_.reset();
    return true;
}
bool PeerProvisionOwner::install(PeerProvision p,AuthSignature signature,std::uint64_t expected,
    std::optional<NetworkTick> now,bool local) noexcept {
    if(!observe(now)||!local||expected!=generation_||generation_==std::numeric_limits<std::uint64_t>::max())return false;
    auto const& c=p.credential;
    if(c.generation!=generation_+1||!nonzero_auth_bytes(c.epoch)||!c.network.link||!c.network.address||
       !c.session||c.expiry<=*now||c.lane!=TransportLane::http||(!c.status&&!c.stop)||
       c.key==root_||p.server_pin==root_||c.key==p.server_pin||
       crypto_core_ed25519_is_valid_point(c.key.data())!=1||
       crypto_core_ed25519_is_valid_point(p.server_pin.data())!=1||
       (active_&&active_->credential.epoch==c.epoch))return false;
    auto bytes=encode_peer_provision(scope_,p);
    if(crypto_core_ed25519_is_valid_point(signature.data())!=1||
       crypto_sign_verify_detached(signature.data(),bytes.data(),static_cast<unsigned long long>(bytes.size()),root_.data())!=0)return false;
    generation_=c.generation;active_=p;return true;
}
bool PeerProvisionOwner::revoke(std::uint64_t expected,std::optional<NetworkTick> now,bool local) noexcept {
    if(!observe(now)||!local||expected!=generation_)return false;
    active_.reset();
    if(generation_==std::numeric_limits<std::uint64_t>::max())retired_=true;
    else ++generation_;
    return true;
}
CredentialPort PeerProvisionOwner::port() const & noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& self=*static_cast<PeerProvisionOwner const*>(p);
        if(!self.active_)return {};
        return self.active_->credential;
    }};
}
}
