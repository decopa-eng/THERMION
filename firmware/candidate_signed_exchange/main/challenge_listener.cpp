#include "challenge_listener.hpp"
#include <cerrno>
#include <fcntl.h>
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
CredentialPort ChallengeListener::scoped_credentials() const noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& self=*static_cast<ChallengeListener const*>(p);
        auto live=self.credentials_.current();
        return !self.retired_&&self.bound_&&live==self.bound_?live:std::nullopt;
    }};
}
ChallengeListener::ChallengeListener(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl,AuthKey seed) noexcept:
    network_(n),credentials_(c),bound_(c.current()),server_(n,scoped_credentials(),s,m,ttl,seed),transport_(server_){
    // The listener's own copy survives its first credential callback.
    // The signer independently erases its copy; erase ours on every path.
    sodium_memzero(seed.data(),seed.size());
}
ChallengeListener::ChallengeListener(NetworkStatusPort n,PeerProvisionOwner& owner,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl,AuthKey seed) noexcept:
    ChallengeListener(n,owner.checked_port(),s,m,ttl,seed){
    provision_=&owner;
    sodium_memzero(seed.data(),seed.size());
    auto provision=owner.current();
    if(!provision||!bound_||provision->credential!=*bound_||server_.public_key()!=provision->server_pin)retire();
}
ChallengeListener::~ChallengeListener(){retire();}
void ChallengeListener::retire() noexcept {
    retired_=true;active_=false;port_=0;
    listener_.reset();transport_.cancel(last_);server_.retire();bound_.reset();
}
bool ChallengeListener::live(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    const bool clock_ok=now&&(!last_||*now>=*last_);
    const bool network_ok=clock_ok&&bound_&&*now<expiry_&&*now<bound_->expiry&&
        addressed_identity(network_.current(now),now)==bound_->network;
    auto current=provision_?provision_->checked_at(now):credentials_.current();
    if(!network_ok||!bound_||current!=bound_||!server_.public_key()){
        retire();return false;
    }
    last_=now;return true;
}
bool ChallengeListener::open(NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(busy_||opened_||retired_)return false;
    Busy busy(busy_);opened_=true;expiry_=expiry;
    if(!bound_||!bound_->generation||!bound_->network.link||!bound_->network.address||!bound_->session||
       bound_->lane!=TransportLane::http||!nonzero_auth_bytes(bound_->key)||!nonzero_auth_bytes(bound_->epoch)||
       (!bound_->status&&!bound_->stop)||expiry>bound_->expiry||!live(now)){retire();return false;}
    listener_.fd_=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(!listener_.valid()){retire();return false;}
    auto fd=listener_.fd_;
#ifdef ESP_PLATFORM
    if(lwip_fcntl(fd,F_SETFL,O_NONBLOCK)<0){retire();return false;}
#else
    auto flags=fcntl(fd,F_GETFL,0);
    if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0){retire();return false;}
#endif
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    socklen_t len=sizeof(addr);
    if(bind(fd,reinterpret_cast<sockaddr*>(&addr),len)!=0||listen(fd,1)!=0||
       getsockname(fd,reinterpret_cast<sockaddr*>(&addr),&len)!=0||len!=sizeof(addr)||
       addr.sin_family!=AF_INET||ntohl(addr.sin_addr.s_addr)!=INADDR_LOOPBACK||!addr.sin_port||
       !live(now)){retire();return false;}
    port_=ntohs(addr.sin_port);return true;
}
ChallengeAccept ChallengeListener::accept_once(SessionToken t,NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(busy_)return ChallengeAccept::rejected;
    Busy busy(busy_);
    if(!opened_||!live(now))return ChallengeAccept::retired;
    if(active_||t.lane!=TransportLane::http||t.network!=bound_->network||
       t.session!=bound_->session||!t.operation||t.operation<=watermark_||
       deadline<=*now||deadline>expiry_)return ChallengeAccept::rejected;
    auto fd=accept(listener_.fd_,nullptr,nullptr);
    if(fd<0){
        if(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR)return ChallengeAccept::pending;
        retire();return ChallengeAccept::retired;
    }
    OwnedStream incoming(fd);
    // An accepted connection burns the reservation even if its frame is bad,
    // times out or transport cannot take ownership. Polls without accept do not.
    watermark_=t.operation;
    if(!live(now))return ChallengeAccept::retired;
    if(!transport_.begin_server(static_cast<OwnedStream&&>(incoming),t,deadline,now)){
        if(!server_.public_key()){retire();return ChallengeAccept::retired;}
        return ChallengeAccept::rejected;
    }
    active_=true;return ChallengeAccept::accepted;
}
ChallengeTcpResult ChallengeListener::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!opened_||!live(now)||!active_)return {};
    auto result=transport_.step(now);
    if(result.progress!=ChallengeTcpProgress::pending)active_=false;
    if(!server_.public_key())retire();
    return result;
}
void ChallengeListener::stop() noexcept {
    if(busy_)return;
    Busy busy(busy_);retire();
}
}
