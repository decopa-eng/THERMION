#pragma once
#include "thm/network_session.hpp"
#include "thm/read_only_query.hpp"
#include <array>
#include <string_view>
namespace thm::qualification {
// IPv4 values use host-order numeric notation (192.168.1.2 = 0xc0a80102).
// Only explicitly admitted RFC1918 unicast addresses, no discovery/DNS.
struct LanTlsEndpoint {
    std::uint32_t peer{},source{};
    std::uint16_t port{};
    // Canonical NUL-terminated OS interface name, zero padded. Platform
    // adapter additionally checks the pinned SDK's actual ifreq capacity.
    std::array<char,16> interface{};
    constexpr bool operator==(LanTlsEndpoint const&) const noexcept=default;
};
[[nodiscard]] constexpr bool private_lan_ipv4(std::uint32_t ip) noexcept {
    return ((ip>>24)==10||(ip>>20)==0xac1||(ip>>16)==0xc0a8)&&
           (ip&255)!=0&&(ip&255)!=255;
}
[[nodiscard]] constexpr bool valid_lan_interface(std::array<char,16> const& name) noexcept {
    if(!name.front()||name.back())return false;
    bool terminated=false;
    for(char ch:name){
        if(!ch){terminated=true;continue;}
        if(terminated||!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||
           (ch>='0'&&ch<='9')||ch=='_'||ch=='-'||ch=='.'))return false;
    }
    return true;
}
[[nodiscard]] constexpr bool valid_lan_endpoint(LanTlsEndpoint const& e) noexcept {
    return e.port&&private_lan_ipv4(e.peer)&&private_lan_ipv4(e.source)&&valid_lan_interface(e.interface);
}
struct LanTlsAdmission {
    LanTlsEndpoint endpoint{};
    candidate::SessionToken token{};
    candidate::ReadOnlyQuery query{};
    std::string_view expected_name{};
    std::array<unsigned char,32> ca_sha256{};
    candidate::NetworkTick deadline{};
};
// Construction-bound local authority must authenticate this exact tuple
// and revalidate its lease on every call. No caller-supplied allow flag
// alone, discovery, TOFU or network-derived trust. Borrowed, serialized.
struct LanTlsTrustPort {
    void* context{};
    bool (*check)(void*,LanTlsAdmission const&,candidate::NetworkTick) noexcept{};
    bool (*claim)(void*,LanTlsAdmission const&,candidate::NetworkTick) noexcept{};
    // delivered is true only after authenticated payload take; cancellation
    // and all failure paths release the lease without renewal eligibility.
    void (*finish)(void*,LanTlsAdmission const&,bool delivered) noexcept{};
    [[nodiscard]] constexpr bool configured() const noexcept{return context&&check&&claim&&finish;}
};

// One locally provisioned operation grant, not a persistent certificate
// store. The caller must independently establish trust in the supplied
// digest and endpoint before provisioning. Never derive trust from a peer.
// The grant and its borrowed port have a serialized, stable lifetime.
// Consuming, revoking or observing expiry is terminal for this instance.
[[nodiscard]] constexpr bool valid_tls_name(std::string_view name) noexcept {
    if(name.empty()||name.size()>63||name.front()=='.'||name.back()=='.')return false;
    for(char ch:name)if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||
                          (ch>='0'&&ch<='9')||ch=='.'||ch=='-'))return false;
    return true;
}
class LanTlsTrustOwner final {
    enum class State : std::uint8_t { empty, armed, active, retired };
    State state_{State::empty};
    LanTlsEndpoint endpoint_{};
    candidate::SessionToken token_{};
    candidate::ReadOnlyQuery query_{};
    std::array<char,64> name_{};
    std::array<unsigned char,32> digest_{};
    candidate::NetworkTick last_{},expires_{},deadline_{};
    [[nodiscard]] bool matches(LanTlsAdmission const& r) const noexcept {
        return r.endpoint==endpoint_&&r.token==token_&&r.query==query_&&
            r.expected_name==std::string_view(name_.data())&&r.ca_sha256==digest_;
    }
    [[nodiscard]] bool fresh(candidate::NetworkTick now) noexcept {
        if(now<last_||now>=expires_||(state_==State::active&&now>=deadline_)){
            revoke();return false;
        }
        last_=now;return true;
    }
    [[nodiscard]] bool claim(LanTlsAdmission const& r,candidate::NetworkTick now) noexcept {
        if(state_!=State::armed||!fresh(now)||!matches(r)||r.deadline<=now||r.deadline>expires_)return false;
        deadline_=r.deadline;state_=State::active;return true;
    }
    [[nodiscard]] bool check(LanTlsAdmission const& r,candidate::NetworkTick now) noexcept {
        return state_==State::active&&fresh(now)&&matches(r)&&r.deadline==deadline_;
    }
    void finish(LanTlsAdmission const& r) noexcept {
        if(state_==State::active&&matches(r)&&r.deadline==deadline_)revoke();
    }
public:
    LanTlsTrustOwner() noexcept=default;
    LanTlsTrustOwner(LanTlsTrustOwner const&)=delete;
    LanTlsTrustOwner& operator=(LanTlsTrustOwner const&)=delete;
    [[nodiscard]] bool provision(LanTlsEndpoint endpoint,candidate::SessionToken token,
        candidate::ReadOnlyQuery query,std::string_view name,std::array<unsigned char,32> digest,
        candidate::NetworkTick now,candidate::NetworkTick expires,bool local_approval) noexcept {
        if(state_!=State::empty||!local_approval||!valid_lan_endpoint(endpoint)||
           token.lane!=candidate::TransportLane::http||!token.network.link||!token.network.address||
           !token.session||!token.operation||candidate::read_only_query_path(query).empty()||
           !valid_tls_name(name)||expires<=now)return false;
        bool nonzero=false;for(auto byte:digest)if(byte)nonzero=true;
        if(!nonzero)return false;
        endpoint_=endpoint;token_=token;query_=query;digest_=digest;
        for(std::size_t i=0;i<name.size();++i)name_[i]=name[i];
        last_=now;expires_=expires;state_=State::armed;return true;
    }
    void revoke() noexcept {
        state_=State::retired;endpoint_={};token_={};query_={};name_.fill(0);
        digest_.fill(0);last_=expires_=deadline_=0;
    }
    [[nodiscard]] bool retired() const noexcept{return state_==State::retired;}
    [[nodiscard]] LanTlsTrustPort port() & noexcept {
        return {this,
            [](void* p,LanTlsAdmission const& r,candidate::NetworkTick now) noexcept {
                return static_cast<LanTlsTrustOwner*>(p)->check(r,now);
            },
            [](void* p,LanTlsAdmission const& r,candidate::NetworkTick now) noexcept {
                return static_cast<LanTlsTrustOwner*>(p)->claim(r,now);
            },
            [](void* p,LanTlsAdmission const& r,bool) noexcept {
                static_cast<LanTlsTrustOwner*>(p)->finish(r);
            }};
    }
    LanTlsTrustPort port() &&=delete;
};
}
