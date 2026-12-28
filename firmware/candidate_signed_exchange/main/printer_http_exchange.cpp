#include "printer_http_exchange.hpp"
#include "platform_clock.hpp"
#include "thm/http_response_reader.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include "thm/snapmaker_status_request.hpp"
#include <sodium.h>
#include <cerrno>
#include <charconv>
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
std::optional<unsigned> peer_port(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);
    int type{};socklen_t tn=sizeof(type);
    if(getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)!=0||tn!=sizeof(type)||type!=SOCK_STREAM||
       getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)!=0||
       getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)!=0||
       an!=sizeof(a)||bn!=sizeof(b)||a.sin_family!=AF_INET||b.sin_family!=AF_INET||
       !a.sin_port||!b.sin_port||ntohl(a.sin_addr.s_addr)!=INADDR_LOOPBACK||
       ntohl(b.sin_addr.s_addr)!=INADDR_LOOPBACK)return {};
    return static_cast<unsigned>(ntohs(b.sin_port));
}
bool pending_error() noexcept {return errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK;}
}
std::optional<NetworkTick> PrinterHttpExchange::fresh_tick() noexcept {
#ifdef THERMION_TEST_NVS
    if(test_clock_)return test_clock_(test_clock_context_);
#endif
    return platform_monotonic_tick();
}
bool PrinterHttpExchange::live(std::optional<NetworkTick> now) noexcept {
    if(!now||*now<last_||*now>=deadline_)return false;
    if(addressed_identity(network_.current(now),now)!=payload_.token.network)return false;
    // A borrowed provider can consume the remaining budget. Do not use
    // its pre-call timestamp to authorize late socket I/O or delivery.
    const auto fresh=fresh_tick();
    if(!platform_within_deadline(fresh,*now,deadline_))return false;
    last_=*fresh;
    return true;
}
void PrinterHttpExchange::cancel() noexcept {
    attempted_=true;stream_.reset();complete_=false;payload_={};
    sodium_memzero(request_.data(),request_.size());length_=sent_=0;
}
bool PrinterHttpExchange::begin(OwnedStream&& incoming,ReadOnlyQuery query,SessionToken token,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    std::string_view path;
    switch(query){
    case ReadOnlyQuery::prusalink_status:path=prusalink_query;break;
    case ReadOnlyQuery::moonraker_status:path=moonraker_query;break;
    default:return false;
    }
    return begin_path(static_cast<OwnedStream&&>(incoming),path,token,deadline,now);
}
bool PrinterHttpExchange::begin_snapmaker(OwnedStream&& incoming,std::string_view confirmed_token,SessionToken token,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(attempted_)return false;
    auto request=make_snapmaker_status_request(SnapmakerProfile::legacy_printing_only,confirmed_token);
    if(!request)return false;
    const bool accepted=begin_path(static_cast<OwnedStream&&>(incoming),request->target(),token,deadline,now);
    sodium_memzero(request->bytes.data(),request->bytes.size());
    return accepted;
}
bool PrinterHttpExchange::begin_path(OwnedStream&& incoming,std::string_view path,SessionToken token,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(attempted_)return false;
    attempted_=true;stream_.emplace(static_cast<OwnedStream&&>(incoming));
    payload_.token=token;deadline_=deadline;
    if(!stream_->valid()||token.lane!=TransportLane::http||!token.network.link||!token.network.address||
       !token.session||!token.operation||!now||deadline<=*now||deadline-*now>1000000||!live(now)){
        cancel();return false;
    }
    const auto port=peer_port(stream_->fd_);
    if(!port){cancel();return false;}
    auto append=[&](std::string_view s) noexcept {
        if(s.size()>request_.size()-length_)return false;
        for(char c:s)request_[length_++]=c;
        return true;
    };
    std::array<char,5> digits{};
    const auto conv=std::to_chars(digits.data(),digits.data()+digits.size(),*port);
    if(conv.ec!=std::errc{}||!append("GET ")||!append(path)||
       !append(" HTTP/1.1\r\nHost: 127.0.0.1:")||
       !append({digits.data(),static_cast<std::size_t>(conv.ptr-digits.data())})||
       !append("\r\nAccept: application/json\r\nConnection: close\r\n\r\n")){
        cancel();return false;
    }
    return true;
}
PrinterHttpProgress PrinterHttpExchange::step(std::optional<NetworkTick> now) noexcept {
    using P=PrinterHttpProgress;
    if(!attempted_||(!stream_&&!complete_))return P::refused;
    if(!live(now)){cancel();return P::refused;}
    if(complete_)return P::delivered;
    if(sent_<length_){
#ifdef ESP_PLATFORM
        constexpr int flags=MSG_DONTWAIT;
#else
        constexpr int flags=MSG_DONTWAIT|MSG_NOSIGNAL;
#endif
        const auto n=send(stream_->fd_,request_.data()+sent_,length_-sent_,flags);
        if(n<0&&pending_error())return P::pending;
        if(n<=0||static_cast<std::size_t>(n)>length_-sent_){cancel();return P::refused;}
        sent_+=static_cast<std::size_t>(n);
        if(sent_==length_)sodium_memzero(request_.data(),request_.size());
        return P::pending;
    }
    // At exact capacity, still probe EOF: a trailing byte must refuse.
    std::uint8_t extra{};
    auto* dst=payload_.size==payload_.bytes.size()?&extra:payload_.bytes.data()+payload_.size;
    const auto capacity=payload_.size==payload_.bytes.size()?std::size_t{1}:payload_.bytes.size()-payload_.size;
    const auto n=recv(stream_->fd_,dst,capacity,MSG_DONTWAIT);
    if(n<0&&pending_error())return P::pending;
    if(n<0||static_cast<std::size_t>(n)>payload_.bytes.size()-payload_.size){cancel();return P::refused;}
    if(n>0){payload_.size+=static_cast<std::size_t>(n);return P::pending;}
    stream_.reset();
    if(!parse_http_response(payload_)){cancel();return P::refused;}
    complete_=true;return P::delivered;
}
std::optional<SessionPayload> PrinterHttpExchange::take(std::optional<NetworkTick> now) noexcept {
    if(!complete_)return {};
    if(!live(now)){cancel();return {};}
    auto result=payload_;cancel();return result;
}
}
