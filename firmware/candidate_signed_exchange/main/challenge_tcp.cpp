#include "challenge_tcp.hpp"
#include <cerrno>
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
ChallengeTcp::~ChallengeTcp(){close_stream(last_);}
void ChallengeTcp::close_stream(std::optional<NetworkTick> now) noexcept {
    if(stream_.valid()&&client_)(void)client_->cancel(now);
    stream_.reset();used_=0;token_={};deadline_=0;
}
bool ChallengeTcp::clock(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    if(!now||(last_&&*now<*last_)){
        retired_=true;close_stream(now);
        if(server_)(void)server_->handle_wire({}, {},false,now);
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
    if(!send_once(stream_.fd_,*request)||shutdown(stream_.fd_,SHUT_WR)!=0){close_stream(now);return false;}
    deadline_=deadline;return true;
}
bool ChallengeTcp::begin_server(OwnedStream&& incoming,SessionToken token,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||!server_||stream_.valid())return false;
    Busy busy(busy_);
    if(!clock(now)||deadline<=*now||token.lane!=TransportLane::http||
       !token.network.link||!token.network.address||!token.session||!token.operation)return false;
    (void)server_->handle_wire({}, {},false,now);
    if(!server_->public_key()||!take(static_cast<OwnedStream&&>(incoming)))return false;
    token_=token;deadline_=deadline;return true;
}
ChallengeTcpResult ChallengeTcp::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!clock(now)||!stream_.valid())return {};
    if(server_){
        (void)server_->handle_wire({}, {},false,now);
        if(!server_->public_key()){close_stream(now);return {};}
    }
    if(*now>=deadline_||(client_&&!client_->awaiting(now))){close_stream(now);return {};}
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
}
