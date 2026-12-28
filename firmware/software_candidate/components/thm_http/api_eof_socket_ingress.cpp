#include "thm/api_eof_socket_ingress.hpp"
#include <cerrno>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "lwip/sockets.h"
#else
#include <sys/socket.h>
#endif
namespace thm::candidate {
ApiEofSocketIngress::ApiEofSocketIngress(NetworkStatusPort n,int fd,SessionToken t,NetworkTick expiry) noexcept:
    network_(n),session_(n),wire_(TransportLane::http,session_.port()),fd_(fd),token_(t),expiry_(expiry){}
ApiSocketProgress ApiEofSocketIngress::retire() noexcept {
    buffer_.fill(0);received_=0;done_=true;ready_=false;
    return ApiSocketProgress::retired;
}
ApiSocketProgress ApiEofSocketIngress::step(std::optional<NetworkTick> now) noexcept {
    if(done_)return ApiSocketProgress::retired;
    if(fd_<0||token_.lane!=TransportLane::http||!token_.session||!token_.operation||
       !now||*now>=expiry_||(last_now_&&*now<*last_now_)||
       addressed_identity(network_.current(now),now)!=token_.network)return retire();
    last_now_=now;
    if(!started_){
        int type{};socklen_t type_len=sizeof(type);
        sockaddr_storage peer{};socklen_t peer_len=sizeof(peer);
        if(getsockopt(fd_,SOL_SOCKET,SO_TYPE,&type,&type_len)!=0||type_len!=sizeof(type)||type!=SOCK_STREAM||
           getpeername(fd_,reinterpret_cast<sockaddr*>(&peer),&peer_len)!=0||!peer_len)return retire();
        if(session_.begin(token_.network,token_.session,expiry_,now)!=SessionResult::accepted)return retire();
        started_=true;
    }
    // Retain at most 256 bytes; the extra byte detects oversize before
    // a completed frame can reach the application decoder.
    auto n=recv(fd_,buffer_.data()+received_,buffer_.size()-received_,MSG_DONTWAIT);
    if(n<0){
        if(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR)return ApiSocketProgress::pending;
        return retire();
    }
    if(n>0){
        received_+=static_cast<std::size_t>(n);
        if(received_>session_capacity)return retire();
        return ApiSocketProgress::pending;
    }
    if(!received_||session_.start(token_,received_,expiry_,now)!=SessionResult::accepted||
       session_.fragment(token_,0,std::span(buffer_).first(received_),true,now)!=SessionResult::complete)return retire();
    buffer_.fill(0);received_=0;done_=true;ready_=true;
    return ApiSocketProgress::unverified_frame;
}
std::optional<SessionPayload> ApiEofSocketIngress::take_unverified(std::optional<NetworkTick> now) noexcept {
    if(!ready_)return {};
    ready_=false;
    if(!now||*now>=expiry_||(last_now_&&*now<*last_now_)||
       addressed_identity(network_.current(now),now)!=token_.network){
        (void)session_.cancel(token_,now);return {};
    }
    auto result=wire_.read(token_,now);
    auto notification=session_.notify(token_,result.has_value(),now);
    if(!result||notification!=SessionResult::notified)return {};
    return result;
}
}
