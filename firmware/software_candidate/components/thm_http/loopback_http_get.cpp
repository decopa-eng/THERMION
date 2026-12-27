#include "thm/loopback_http_get.hpp"
#include "thm/http_response_reader.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <charconv>
#include <poll.h>
#include <string_view>
#include <sys/socket.h>
namespace thm::candidate {
namespace {
using Clock=std::chrono::steady_clock;
std::optional<unsigned> peer_port(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);int type{};socklen_t tn=sizeof(type);
    if(getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)!=0||
       getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)!=0||
       getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)!=0||type!=SOCK_STREAM||
       an!=sizeof(a)||bn!=sizeof(b)||a.sin_family!=AF_INET||b.sin_family!=AF_INET||
       ntohl(a.sin_addr.s_addr)!=INADDR_LOOPBACK||ntohl(b.sin_addr.s_addr)!=INADDR_LOOPBACK||
       !b.sin_port)return {};
    return static_cast<unsigned>(ntohs(b.sin_port));
}
bool ready(int fd,short events,Clock::time_point end) noexcept {
    for(;;){
        auto left=end-Clock::now();if(left<=Clock::duration::zero())return false;
        pollfd p{fd,events,0};
        int rc=poll(&p,1,static_cast<int>(std::chrono::ceil<std::chrono::milliseconds>(left).count()));
        if(rc<0&&errno==EINTR)continue;
        return rc>0&&Clock::now()<end&&(p.revents&(POLLERR|POLLNVAL))==0&&
            ((p.revents&events)!=0||(events==POLLIN&&(p.revents&POLLHUP)!=0));
    }
}
}
std::optional<SessionPayload> loopback_http_get(int fd,ReadOnlyQuery query,SessionToken t,
    std::chrono::milliseconds budget) noexcept {
    if(t.lane!=TransportLane::http||!t.network.link||!t.network.address||!t.session||
       !t.operation||budget.count()<=0||budget>std::chrono::seconds(1))return {};
    std::string_view path;
    switch(query){
    case ReadOnlyQuery::prusalink_status:path="/api/v1/status";break;
    case ReadOnlyQuery::moonraker_status:path="/printer/objects/query?webhooks=state&print_stats=state&virtual_sdcard=progress";break;
    default:return {};
    }
    auto port=peer_port(fd);if(!port)return {};
    auto end=Clock::now()+budget;
    std::array<char,192> request{};std::size_t used{};
    auto append=[&](std::string_view s) noexcept {
        if(s.size()>request.size()-used)return false;
        for(char c:s)request[used++]=c;
        return true;
    };
    std::array<char,5> digits{};
    auto conv=std::to_chars(digits.data(),digits.data()+digits.size(),*port);
    if(conv.ec!=std::errc{}||!append("GET ")||!append(path)||
       !append(" HTTP/1.1\r\nHost: 127.0.0.1:")||
       !append({digits.data(),static_cast<std::size_t>(conv.ptr-digits.data())})||
       !append("\r\nAccept: application/json\r\nConnection: close\r\n\r\n"))return {};
    std::string_view remaining(request.data(),used);
    while(!remaining.empty()){
        if(!ready(fd,POLLOUT,end))return {};
        auto n=send(fd,remaining.data(),remaining.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
        if(n<=0)return {};
        remaining.remove_prefix(static_cast<std::size_t>(n));
    }
    // Read through EOF to reject trailing/pipelined data. No truncated success.
    std::array<std::uint8_t,session_capacity+1> bytes{};std::size_t size{};
    for(;;){
        if(!ready(fd,POLLIN,end))return {};
        auto n=recv(fd,bytes.data()+size,bytes.size()-size,MSG_DONTWAIT);
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
        if(n<0)return {};
        if(!n)break;
        size+=static_cast<std::size_t>(n);
        if(size>session_capacity)return {};
    }
    if(Clock::now()>=end||!size)return {};
    SessionPayload payload{t,size,{}};
    for(std::size_t i=0;i<size;++i)payload.bytes[i]=bytes[i];
    if(!parse_http_response(payload)||Clock::now()>=end)return {};
    return payload;
}
}
