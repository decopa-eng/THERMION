#include "thm/loopback_http.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <poll.h>
#include <sys/socket.h>
#include <string_view>
namespace thm::candidate {
namespace {
using Clock=std::chrono::steady_clock;
bool loopback(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);int type{};socklen_t tn=sizeof(type);
    return getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)==0&&getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)==0&&
        getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)==0&&type==SOCK_STREAM&&an==sizeof(a)&&bn==sizeof(b)&&
        a.sin_family==AF_INET&&b.sin_family==AF_INET&&ntohl(a.sin_addr.s_addr)==INADDR_LOOPBACK&&ntohl(b.sin_addr.s_addr)==INADDR_LOOPBACK;
}
bool wait(int fd,short events,Clock::time_point end) noexcept {
    for(;;){auto left=end-Clock::now();if(left<=Clock::duration::zero())return false;
        auto ms=std::chrono::ceil<std::chrono::milliseconds>(left).count();
        pollfd p{fd,events,0};int r=poll(&p,1,static_cast<int>(ms));
        if(r<0&&errno==EINTR)continue;
        return r>0&&(p.revents&(events|POLLHUP))!=0&&(p.revents&(POLLERR|POLLNVAL))==0;
    }
}
bool reply(int fd,std::string_view data,Clock::time_point end) noexcept {
    while(!data.empty()){
        if(!wait(fd,POLLOUT,end))return false;
        auto n=send(fd,data.data(),data.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
        if(n<=0)return false;
        data.remove_prefix(static_cast<std::size_t>(n));
    }return true;
}
}
LoopbackExchange serve_loopback_http(int fd,HttpSessionOwner& session,SignedApiIngress& api,
    SessionToken t,NetworkTick expiry,NetworkTick now,std::chrono::milliseconds budget) noexcept {
    if(t.lane!=TransportLane::http||expiry<=now||budget.count()<=0||budget>std::chrono::seconds(1)||!loopback(fd))return {};
    auto end=Clock::now()+budget;
    // Extra byte detects oversized input without truncation. EOF is required,
    // so pipelined or trailing bytes cannot be silently ignored.
    std::array<std::uint8_t,session_capacity+1> bytes{};std::size_t size{};
    for(;;){
        if(!wait(fd,POLLIN,end))return {};
        auto n=recv(fd,bytes.data()+size,bytes.size()-size,MSG_DONTWAIT);
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
        if(n<0)return {};
        if(!n)break;
        size+=static_cast<std::size_t>(n);if(size>session_capacity)return {};
    }
    if(!size||Clock::now()>=end||session.start(t,size,expiry,now)!=SessionResult::accepted)return {};
    if(session.fragment(t,0,std::span(bytes).first(size),true,now)!=SessionResult::complete){(void)session.cancel(t,now);return {};}
    auto result=api.handle(t,now);
    // A reply indicates only the API outcome, not physical actuation or a
    // complete status representation. Socket failure never retries dispatch.
    std::string_view response="HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    if(result.outcome==ApiOutcome::status_available||result.outcome==ApiOutcome::stop_applied_mock)
        response="HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    bool sent=reply(fd,response,end);
    if(session.notify(t,sent,now)==SessionResult::refused)(void)session.cancel(t,now);
    return {sent?LoopbackResult::replied:LoopbackResult::reply_failed,result.outcome};
}
}
