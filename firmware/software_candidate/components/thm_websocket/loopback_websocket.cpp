#include "thm/loopback_websocket.hpp"
#include "thm/protocol_messages.hpp"
#include <arpa/inet.h>
#include <charconv>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <cerrno>
#include <poll.h>
#include <sys/socket.h>
namespace thm::candidate {
namespace {
using Clock=std::chrono::steady_clock;
std::optional<unsigned> local_port(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);int type{};socklen_t tn=sizeof(type);
    if(!(getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)==0&&
        getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)==0&&
        getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)==0&&type==SOCK_STREAM&&
        an==sizeof(a)&&bn==sizeof(b)&&a.sin_family==AF_INET&&b.sin_family==AF_INET&&
        ntohl(a.sin_addr.s_addr)==INADDR_LOOPBACK&&ntohl(b.sin_addr.s_addr)==INADDR_LOOPBACK&&b.sin_port))return {};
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
bool write_all(int fd,std::span<std::uint8_t const> bytes,Clock::time_point end) noexcept {
    while(!bytes.empty()){
        if(!ready(fd,POLLOUT,end))return false;
        auto n=send(fd,bytes.data(),bytes.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
        if(n<=0)return false;
        bytes=bytes.subspan(static_cast<std::size_t>(n));
    }return Clock::now()<end;
}
bool read_all(int fd,std::span<std::uint8_t> bytes,Clock::time_point end) noexcept {
    while(!bytes.empty()){
        if(!ready(fd,POLLIN,end))return false;
        auto n=recv(fd,bytes.data(),bytes.size(),MSG_DONTWAIT);
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
        if(n<=0)return false;
        bytes=bytes.subspan(static_cast<std::size_t>(n));
    }return Clock::now()<end;
}

constexpr char lower(char c) noexcept{return c>='A'&&c<='Z'?static_cast<char>(c-'A'+'a'):c;}
bool iequal(std::string_view a,std::string_view b) noexcept {
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i)if(lower(a[i])!=lower(b[i]))return false;
    return true;
}
std::string_view trim(std::string_view s) noexcept{
    while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);
    while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);
    return s;
}
std::optional<std::array<unsigned char,29>> expected_accept(std::span<unsigned char const,24> key) noexcept {
    constexpr std::string_view guid="258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::array<unsigned char,60> data{};
    for(std::size_t i=0;i<key.size();++i)data[i]=key[i];
    for(std::size_t i=0;i<guid.size();++i)data[key.size()+i]=static_cast<unsigned char>(guid[i]);
    std::array<unsigned char,EVP_MAX_MD_SIZE> digest{};unsigned int n{};
    // SHA-1 here is the RFC 6455 handshake transform, not authentication.
    if(EVP_Digest(data.data(),data.size(),digest.data(),&n,EVP_sha1(),nullptr)!=1||n!=20)return {};
    std::array<unsigned char,29> out{};
    if(EVP_EncodeBlock(out.data(),digest.data(),20)!=28)return {};
    return out;
}
bool upgrade(std::string_view s,std::string_view accept) noexcept {
    constexpr std::string_view status="HTTP/1.1 101 Switching Protocols\r\n";
    if(!s.starts_with(status))return false;
    s.remove_prefix(status.size());
    bool u{},c{},a{};
    for(;;){
        auto end=s.find("\r\n");if(end==s.npos)return false;
        auto line=s.substr(0,end);s.remove_prefix(end+2);
        if(line.empty())return u&&c&&a&&s.empty();
        auto colon=line.find(':');if(colon==line.npos)return false;
        auto name=line.substr(0,colon),value=trim(line.substr(colon+1));
        if(iequal(name,"Upgrade")){if(u||!iequal(value,"websocket"))return false;u=true;}
        else if(iequal(name,"Connection")){if(c||!iequal(value,"Upgrade"))return false;c=true;}
        else if(iequal(name,"Sec-WebSocket-Accept")){if(a||value!=accept)return false;a=true;}
        else return false; // closed fixture header profile, no extensions/subprotocol
    }
}
}
std::optional<SessionPayload> loopback_websocket_read(int fd,SessionToken t,
    std::chrono::milliseconds budget) noexcept {
    if(t.lane!=TransportLane::websocket||!t.network.link||!t.network.address||!t.session||!t.operation||
       budget.count()<=0||budget>std::chrono::seconds(1))return {};
    auto port=local_port(fd);if(!port)return {};
    auto end=Clock::now()+budget;
    std::array<unsigned char,16> nonce{};std::array<unsigned char,25> key{};
    if(RAND_bytes(nonce.data(),16)!=1||EVP_EncodeBlock(key.data(),nonce.data(),16)!=24)return {};
    auto accept=expected_accept(std::span(key).first<24>());if(!accept)return {};
    std::array<char,256> request{};std::size_t used{};
    auto append=[&](std::string_view s) noexcept{
        if(s.size()>request.size()-used)return false;
        for(char c:s)request[used++]=c;
        return true;
    };
    std::array<char,5> digits{};auto conv=std::to_chars(digits.data(),digits.data()+digits.size(),*port);
    if(conv.ec!=std::errc{}||!append("GET /thermion/advisory HTTP/1.1\r\nHost: 127.0.0.1:")||
       !append({digits.data(),static_cast<std::size_t>(conv.ptr-digits.data())})||
       !append("\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ")||
       !append({reinterpret_cast<char const*>(key.data()),24})||
       !append("\r\nSec-WebSocket-Version: 13\r\n\r\n"))return {};
    if(!write_all(fd,{reinterpret_cast<std::uint8_t const*>(request.data()),used},end))return {};
    // Byte-granular header acquisition leaves the subsequent frame unread.
    std::array<std::uint8_t,512> header{};std::size_t n{};
    while(n<header.size()){
        if(!read_all(fd,std::span(header).subspan(n,1),end))return {};
        ++n;
        auto s=std::string_view(reinterpret_cast<char const*>(header.data()),n);
        if(s.ends_with("\r\n\r\n"))break;
    }
    if(!upgrade({reinterpret_cast<char const*>(header.data()),n},
        {reinterpret_cast<char const*>(accept->data()),28}))return {};
    SessionPayload p{t,0,{}};
    if(!read_all(fd,std::span(p.bytes).first(2),end)||p.bytes[0]!=0x81||(p.bytes[1]&0x80U))return {};
    std::size_t offset=2,len=p.bytes[1];
    if(len==127)return {};
    if(len==126){
        if(!read_all(fd,std::span(p.bytes).subspan(2,2),end))return {};
        len=static_cast<std::size_t>(p.bytes[2])*256U+p.bytes[3];offset=4;
        if(len<126)return {};
    }
    if(!len||len>p.bytes.size()-offset||!read_all(fd,std::span(p.bytes).subspan(offset,len),end))return {};
    p.size=offset+len;
    if(!parse_websocket_text(p))return {};
    // Client Close frames are masked using a fresh unpredictable mask.
    std::array<std::uint8_t,8> close{0x88,0x82,0,0,0,0,0,0};
    if(RAND_bytes(close.data()+2,4)!=1)return {};
    close[6]=static_cast<std::uint8_t>(0x03U^close[2]);close[7]=static_cast<std::uint8_t>(0xe8U^close[3]);
    std::array<std::uint8_t,2> ack{};
    if(!write_all(fd,close,end)||!read_all(fd,ack,end)||ack[0]!=0x88)return {};
    if(ack[1]==2){
        std::array<std::uint8_t,2> code{};
        if(!read_all(fd,code,end)||code!=std::array<std::uint8_t,2>{3,232})return {};
    }else if(ack[1]!=0)return {};
    if(Clock::now()>=end)return {};
    return p;
}
}
