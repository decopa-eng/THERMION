#include "thm/loopback_mqtt.hpp"
#include "thm/protocol_messages.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <poll.h>
#include <sys/socket.h>
namespace thm::candidate {
namespace {
using Clock=std::chrono::steady_clock;
bool local_socket(int fd) noexcept {
    sockaddr_in a{},b{};socklen_t an=sizeof(a),bn=sizeof(b);int type{};socklen_t tn=sizeof(type);
    return getsockname(fd,reinterpret_cast<sockaddr*>(&a),&an)==0&&
        getpeername(fd,reinterpret_cast<sockaddr*>(&b),&bn)==0&&
        getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&tn)==0&&type==SOCK_STREAM&&
        an==sizeof(a)&&bn==sizeof(b)&&a.sin_family==AF_INET&&b.sin_family==AF_INET&&
        ntohl(a.sin_addr.s_addr)==INADDR_LOOPBACK&&ntohl(b.sin_addr.s_addr)==INADDR_LOOPBACK;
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
}
std::optional<SessionPayload> loopback_bambu_report(int fd,std::string_view serial,
    SessionToken t,std::chrono::milliseconds budget) noexcept {
    if(t.lane!=TransportLane::mqtt||!t.network.link||!t.network.address||!t.session||!t.operation||
       budget.count()<=0||budget>std::chrono::seconds(1)||serial.empty()||serial.size()>32)return {};
    for(char c:serial)if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')))return {};
    if(!local_socket(fd))return {};
    auto end=Clock::now()+budget;
    std::array<char,46> topic{};std::size_t size{};
    for(auto part:{std::string_view("device/"),serial,std::string_view("/report")})
        for(char c:part)topic[size++]=c;
    // Clean session, MQTT 3.1.1, no will/credentials, keepalive disabled for
    // this one bounded exchange, fixed test-only client identifier.
    constexpr std::array<std::uint8_t,22> connect{
        0x10,20,0,4,'M','Q','T','T',4,2,0,0,0,8,'t','h','m','-','t','e','s','t'};
    std::array<std::uint8_t,4> connack{};
    if(!write_all(fd,connect,end)||!read_all(fd,connack,end)||
       connack!=std::array<std::uint8_t,4>{0x20,2,0,0})return {};
    std::array<std::uint8_t,53> sub{};
    sub[0]=0x82;sub[1]=static_cast<std::uint8_t>(size+5);sub[2]=0;sub[3]=1;
    sub[4]=0;sub[5]=static_cast<std::uint8_t>(size);
    for(std::size_t i=0;i<size;++i)sub[6+i]=static_cast<std::uint8_t>(topic[i]);
    sub[6+size]=0;
    std::array<std::uint8_t,5> suback{};
    if(!write_all(fd,std::span(sub).first(size+7),end)||!read_all(fd,suback,end)||
       suback!=std::array<std::uint8_t,5>{0x90,3,0,1,0})return {};
    SessionPayload p{t,0,{}};
    if(!read_all(fd,std::span(p.bytes).first(2),end)||p.bytes[0]!=0x30)return {};
    std::size_t offset=2,remaining=p.bytes[1]&0x7fU;
    if(p.bytes[1]&0x80U){
        if(!read_all(fd,std::span(p.bytes).subspan(2,1),end)||!p.bytes[2]||(p.bytes[2]&0x80U))return {};
        remaining+=static_cast<std::size_t>(p.bytes[2])*128U;++offset;
    }
    if(remaining<3||remaining>p.bytes.size()-offset||
       !read_all(fd,std::span(p.bytes).subspan(offset,remaining),end))return {};
    p.size=offset+remaining;
    if(!parse_mqtt_publish(p,{topic.data(),size}))return {};
    constexpr std::array<std::uint8_t,2> disconnect{0xe0,0};
    if(!write_all(fd,disconnect,end))return {};
    return p;
}
}
