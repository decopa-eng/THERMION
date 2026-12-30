#include "local_stream.hpp"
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
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace detail {
bool local_stream(int fd) noexcept {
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
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    (void)lwip_close(fd);
#else
    (void)close(fd);
#endif
}
void LoopbackConnector::cancel() noexcept {
    terminal_=true;connected_=false;stream_.reset();
}
bool LoopbackConnector::begin(std::uint16_t port,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(started_||terminal_)return false;
    started_=true;
    if(!port||!now||deadline<=*now){cancel();return false;}
    last_=now;deadline_=deadline;port_=port;
    stream_.fd_=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(!stream_.valid()){cancel();return false;}
    auto fd=stream_.fd_;
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    if(lwip_fcntl(fd,F_SETFL,O_NONBLOCK)<0){cancel();return false;}
#else
    auto flags=fcntl(fd,F_GETFL,0);
    if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0){cancel();return false;}
#endif
    sockaddr_in address{};
    address.sin_family=AF_INET;address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    address.sin_port=htons(port_);
    auto result=connect(fd,reinterpret_cast<sockaddr*>(&address),sizeof(address));
    if(result==0)return true; // step still verifies SO_ERROR and endpoints.
    if(errno==EINPROGRESS||errno==EWOULDBLOCK||errno==EALREADY)return true;
    cancel();return false;
}
bool LoopbackConnector::observe(std::optional<NetworkTick> now) noexcept {
    if(!started_||terminal_||!stream_.valid())return false;
    if(!now||!last_||*now<*last_||*now>=deadline_){cancel();return false;}
    last_=now;return true;
}
LoopbackConnectProgress LoopbackConnector::step(std::optional<NetworkTick> now) noexcept {
    using Progress=LoopbackConnectProgress;
    if(!observe(now))return Progress::refused;
    if(connected_)return Progress::connected;
    pollfd descriptor{};
    descriptor.fd=stream_.fd_;descriptor.events=POLLOUT;
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    auto result=lwip_poll(&descriptor,1,0);
#else
    auto result=poll(&descriptor,1,0);
#endif
    if(result==0||(result<0&&errno==EINTR))return Progress::pending;
    // POSIX and lwIP use different signedness for poll event masks.
    // Interpret revents as the unsigned bit field, not a signed count.
    const auto events=static_cast<unsigned>(static_cast<std::uint16_t>(descriptor.revents));
    constexpr auto errors=static_cast<unsigned>(POLLERR)|static_cast<unsigned>(POLLHUP)|
                          static_cast<unsigned>(POLLNVAL);
    constexpr auto writable=static_cast<unsigned>(POLLOUT);
    if(result<0||(events&errors)||!(events&writable)){cancel();return Progress::refused;}
    int error{};socklen_t length=sizeof(error);
    sockaddr_in peer{};socklen_t peer_length=sizeof(peer);
    if(getsockopt(stream_.fd_,SOL_SOCKET,SO_ERROR,&error,&length)!=0||
       length!=sizeof(error)||error||!detail::local_stream(stream_.fd_)||
       getpeername(stream_.fd_,reinterpret_cast<sockaddr*>(&peer),&peer_length)!=0||
       peer_length!=sizeof(peer)||ntohs(peer.sin_port)!=port_){cancel();return Progress::refused;}
    connected_=true;return Progress::connected;
}
std::optional<OwnedStream> LoopbackConnector::take(std::optional<NetworkTick> now) noexcept {
    if(step(now)!=LoopbackConnectProgress::connected)return {};
    terminal_=true;connected_=false;
    return std::optional<OwnedStream>(std::in_place,static_cast<OwnedStream&&>(stream_));
}
}
