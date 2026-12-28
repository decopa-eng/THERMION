#include "loopback_listener.hpp"
#include <cerrno>
#include <fcntl.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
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
CredentialPort LoopbackListener::scoped_credentials() const noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& self=*static_cast<LoopbackListener const*>(p);
        auto live=self.credentials_.current();
        return self.bound_&&live==self.bound_?live:std::nullopt;
    }};
}
LoopbackListener::LoopbackListener(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl) noexcept:network_(n),credentials_(c),exchange_(n,scoped_credentials(),s,m,ttl){}
LoopbackListener::~LoopbackListener(){retire();}
void LoopbackListener::retire() noexcept {
    retired_=true;active_=false;port_=0;identity_.reset();bound_.reset();
    listener_.reset();(void)exchange_.cancel();
}
bool LoopbackListener::live(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    if(!now||(last_now_&&*now<*last_now_)||!identity_||!bound_||*now>=expiry_||*now>=bound_->expiry||
       credentials_.current()!=bound_||
       addressed_identity(network_.current(now),now)!=identity_){
        retire();return false;
    }
    last_now_=now;return true;
}
bool LoopbackListener::open(NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(busy_||opened_||retired_)return false;
    Busy b(busy_);opened_=true;
    if(!now||expiry<=*now){retire();return false;}
    identity_=addressed_identity(network_.current(now),now);
    expiry_=expiry;last_now_=now;
    bound_=credentials_.current();
    if(!identity_||!bound_||!bound_->generation||!bound_->session||bound_->network!=identity_||
       bound_->lane!=TransportLane::http||!nonzero_auth_bytes(bound_->key)||!nonzero_auth_bytes(bound_->epoch)||
       (!bound_->status&&!bound_->stop)||expiry>bound_->expiry){retire();return false;}
    listener_.fd_=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(!listener_.valid()){retire();return false;}
    auto fd=listener_.fd_;
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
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
LocalAccept LoopbackListener::accept_once(SessionToken t,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(busy_)return LocalAccept::rejected;
    Busy b(busy_);
    if(!opened_||!live(now))return LocalAccept::retired;
    if(active_||t.network!=identity_||t.lane!=TransportLane::http||t.session!=bound_->session||!t.operation||
       expiry<=*now||expiry>expiry_)return LocalAccept::rejected;
    auto fd=accept(listener_.fd_,nullptr,nullptr);
    if(fd<0){
        if(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR)return LocalAccept::pending;
        retire();return LocalAccept::retired;
    }
    OwnedStream incoming(fd);
    if(!live(now))return LocalAccept::retired;
    if(!exchange_.begin(static_cast<OwnedStream&&>(incoming),t,expiry,now))return LocalAccept::rejected;
    active_=true;return LocalAccept::accepted;
}
ExchangeProgress LoopbackListener::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return ExchangeProgress::closed_without_reply;
    Busy b(busy_);
    if(!opened_||!live(now)||!active_)return ExchangeProgress::closed_without_reply;
    auto result=exchange_.step(now);
    if(result!=ExchangeProgress::pending)active_=false;
    return result;
}
void LoopbackListener::stop() noexcept {
    if(busy_)return;
    Busy b(busy_);retire();
}
}
