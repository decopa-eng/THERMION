#include "owned_loopback_exchange.hpp"
#ifdef ESP_PLATFORM
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
bool local_tcp(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);
    int type{};socklen_t tn=sizeof(type);
    return getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)==0&&tn==sizeof(type)&&type==SOCK_STREAM&&
        getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)==0&&
        getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)==0&&an==sizeof(a)&&bn==sizeof(b)&&
        a.sin_family==AF_INET&&b.sin_family==AF_INET&&a.sin_port&&b.sin_port&&
        ntohl(a.sin_addr.s_addr)==INADDR_LOOPBACK&&ntohl(b.sin_addr.s_addr)==INADDR_LOOPBACK;
}
}
void OwnedStream::reset() noexcept {
    int const fd=fd_;fd_=-1;
    if(fd<0)return;
    // Never retry close: the numeric descriptor may already be reused.
#ifdef ESP_PLATFORM
    (void)lwip_close(fd);
#else
    (void)close(fd);
#endif
}
OwnedLoopbackExchange::OwnedLoopbackExchange(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl) noexcept:exchange_(n,c,s,m,ttl){}
OwnedLoopbackExchange::~OwnedLoopbackExchange(){(void)exchange_.cancel();stream_.reset();}
bool OwnedLoopbackExchange::begin(OwnedStream&& incoming,SessionToken t,NetworkTick expiry,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||stream_.valid()||!incoming.valid())return false;
    Busy b(busy_);
    stream_.fd_=incoming.fd_;incoming.fd_=-1;
    if(!local_tcp(stream_.fd_)||!exchange_.begin(stream_.fd_,t,expiry,now)){
        stream_.reset();return false;
    }
    return true;
}
ExchangeProgress OwnedLoopbackExchange::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return ExchangeProgress::closed_without_reply;
    Busy b(busy_);
    auto result=exchange_.step(now);
    if(result!=ExchangeProgress::pending)stream_.reset();
    return result;
}
bool OwnedLoopbackExchange::cancel() noexcept {
    if(busy_||!stream_.valid())return false;
    Busy b(busy_);
    auto result=exchange_.cancel();stream_.reset();return result;
}
}
