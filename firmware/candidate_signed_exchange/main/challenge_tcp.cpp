#include "challenge_tcp.hpp"
#include <cerrno>
#include <fcntl.h>
#ifdef ESP_PLATFORM
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
bool local_stream(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);
    int type{};socklen_t tn=sizeof(type);
    return getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)==0&&tn==sizeof(type)&&type==SOCK_STREAM&&
        getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)==0&&
        getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)==0&&an==sizeof(a)&&bn==sizeof(b)&&
        a.sin_family==AF_INET&&b.sin_family==AF_INET&&a.sin_port&&b.sin_port&&
        ntohl(a.sin_addr.s_addr)==INADDR_LOOPBACK&&ntohl(b.sin_addr.s_addr)==INADDR_LOOPBACK;
}
bool send_once(int fd,std::span<std::uint8_t const> data) noexcept {
#ifdef ESP_PLATFORM
    constexpr int flags=MSG_DONTWAIT;
#else
    constexpr int flags=MSG_DONTWAIT|MSG_NOSIGNAL;
#endif
    auto n=send(fd,data.data(),data.size(),flags);
    return n>=0&&static_cast<std::size_t>(n)==data.size();
}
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
#ifdef ESP_PLATFORM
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
LoopbackConnectProgress LoopbackConnector::step(std::optional<NetworkTick> now) noexcept {
    using Progress=LoopbackConnectProgress;
    if(!started_||terminal_||!stream_.valid())return Progress::refused;
    if(!now||!last_||*now<*last_||*now>=deadline_){cancel();return Progress::refused;}
    last_=now;
    if(connected_)return Progress::connected;
    pollfd descriptor{};
    descriptor.fd=stream_.fd_;descriptor.events=POLLOUT;
#ifdef ESP_PLATFORM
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
       length!=sizeof(error)||error||!local_stream(stream_.fd_)||
       getpeername(stream_.fd_,reinterpret_cast<sockaddr*>(&peer),&peer_length)!=0||
       peer_length!=sizeof(peer)||ntohs(peer.sin_port)!=port_){cancel();return Progress::refused;}
    connected_=true;return Progress::connected;
}
std::optional<OwnedStream> LoopbackConnector::take(std::optional<NetworkTick> now) noexcept {
    if(step(now)!=LoopbackConnectProgress::connected)return {};
    terminal_=true;connected_=false;
    return std::optional<OwnedStream>(std::in_place,static_cast<OwnedStream&&>(stream_));
}
ChallengeTcp::~ChallengeTcp(){close_stream(last_);}
void ChallengeTcp::close_stream(std::optional<NetworkTick> now) noexcept {
    if(stream_.valid()&&client_&&client_->owns_pending(token_))(void)client_->cancel(now);
    stream_.reset();used_=0;token_={};deadline_=0;
}
bool ChallengeTcp::clock(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    if(!now||(last_&&*now<*last_)){
        retired_=true;close_stream(now);
        if(server_)(void)server_->tick(now);
        return false;
    }
    last_=now;return true;
}
bool ChallengeTcp::take(OwnedStream&& incoming) noexcept {
    if(!incoming.valid())return false;
    stream_.fd_=incoming.fd_;incoming.fd_=-1;
    if(!local_stream(stream_.fd_)){stream_.reset();return false;}
    return true;
}
bool ChallengeTcp::begin_client(OwnedStream&& incoming,ApiRequest req,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||!client_||stream_.valid())return false;
    Busy busy(busy_);
    if(!clock(now)||deadline<=*now||!take(static_cast<OwnedStream&&>(incoming)))return false;
    auto request=client_->begin(req,deadline,now);
    if(!request){stream_.reset();return false;}
    token_=req.token; // Bind cancellation and reply processing to this socket's operation.
    if(!send_once(stream_.fd_,*request)||shutdown(stream_.fd_,SHUT_WR)!=0){close_stream(now);return false;}
    deadline_=deadline;return true;
}
ConnectedClientStart ChallengeTcp::start_connected_client(LoopbackConnector& connector,ApiRequest request,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    using Start=ConnectedClientStart;
    if(busy_||!client_||stream_.valid())return Start::refused;
    if(!clock(now)||deadline<=*now){connector.cancel();return Start::refused;}
    const auto progress=connector.step(now);
    if(progress==LoopbackConnectProgress::pending)return Start::pending;
    if(progress!=LoopbackConnectProgress::connected){connector.cancel();return Start::refused;}
    auto incoming=connector.take(now);
    if(!incoming){connector.cancel();return Start::refused;}
    // No provider callbacks occurred before ownership transfer. The normal
    // by-value begin path now reserves and signs the request, exactly once.
    return begin_client(static_cast<OwnedStream&&>(*incoming),request,deadline,now)?
        Start::started:Start::refused;
}
bool ChallengeTcp::begin_server(OwnedStream&& incoming,SessionToken token,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||!server_||stream_.valid())return false;
    Busy busy(busy_);
    if(!clock(now)||deadline<=*now||token.lane!=TransportLane::http||
       !token.network.link||!token.network.address||!token.session||!token.operation)return false;
    if(!server_->tick(now)||!take(static_cast<OwnedStream&&>(incoming)))return false;
    token_=token;deadline_=deadline;return true;
}
ChallengeTcpResult ChallengeTcp::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!clock(now)||!stream_.valid())return {};
    if(server_&&!server_->tick(now)){close_stream(now);return {};}
    if(*now>=deadline_||(client_&&(!client_->owns_pending(token_)||!client_->awaiting(now)))){close_stream(now);return {};}
    const auto capacity=client_?input_.size():challenged_request_size+1;
    auto n=recv(stream_.fd_,input_.data()+used_,capacity-used_,MSG_DONTWAIT);
    if(n<0){
        if(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR)return {ChallengeTcpProgress::pending,{}};
        close_stream(now);return {ChallengeTcpProgress::io_failed,{}};
    }
    if(n>0){
        used_+=static_cast<std::size_t>(n);
        if(used_>=capacity){close_stream(now);return {};}
        return {ChallengeTcpProgress::pending,{}};
    }
    auto data=std::span(input_).first(used_);
    if(client_){
        auto claim=client_->finish(data,true,now);
        stream_.reset();used_=0;token_={};deadline_=0;
        return {claim?ChallengeTcpProgress::verified:ChallengeTcpProgress::refused,claim};
    }
    auto reply=server_->handle_wire(token_,data,true,now);
    if(!reply){close_stream(now);return {};}
    bool sent=send_once(stream_.fd_,std::span(reply->bytes).first(reply->size));
    close_stream(now);return {sent?ChallengeTcpProgress::sent:ChallengeTcpProgress::io_failed,{}};
}
void ChallengeTcp::cancel(std::optional<NetworkTick> now) noexcept {
    if(busy_)return;
    Busy busy(busy_);
    if(!clock(now))return;
    close_stream(now);
}
bool LocalClientExchange::begin_issued(std::uint16_t port,IssuedLocalRequest const& issued,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(busy_||phase_!=Phase::idle)return false;
    const auto* owner=tcp_.client_->provision_owner();
    if(!owner||!owner->matches_issued(issued)){phase_=Phase::terminal;return false;}
    // The raw begin snapshots by value before its live credential callback.
    // The fixed client credential is checked again there and at signing.
    return begin(port,issued.request_,deadline,now);
}
bool LocalClientExchange::begin(std::uint16_t port,ApiRequest request,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||phase_!=Phase::idle)return false;
    Busy busy(busy_);
    // Capture the entire request and deadline before the live credential
    // callback. A refusal opens no socket and consumes no new operation.
    request_=request;deadline_=deadline;
    if(!port||!tcp_.client_->preflight(request_,deadline_,now)||
       !connector_.begin(port,deadline_,now)){phase_=Phase::terminal;return false;}
    phase_=Phase::connecting;return true;
}
ChallengeTcpResult LocalClientExchange::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(phase_==Phase::connecting){
        switch(tcp_.start_connected_client(connector_,request_,deadline_,now)){
        case ConnectedClientStart::pending:return {ChallengeTcpProgress::pending,{}};
        case ConnectedClientStart::started:
            phase_=Phase::exchanging;
            return {ChallengeTcpProgress::pending,{}};
        case ConnectedClientStart::refused:
            connector_.cancel();phase_=Phase::terminal;return {};
        }
    }
    if(phase_!=Phase::exchanging)return {};
    auto result=tcp_.step(now);
    if(result.progress!=ChallengeTcpProgress::pending)phase_=Phase::terminal;
    return result;
}
void LocalClientExchange::cancel(std::optional<NetworkTick> now) noexcept {
    if(busy_||phase_==Phase::terminal)return;
    Busy busy(busy_);
    connector_.cancel();
    if(phase_==Phase::exchanging)tcp_.cancel(now);
    phase_=Phase::terminal;
}
}
