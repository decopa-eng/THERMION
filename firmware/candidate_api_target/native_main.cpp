#include "thm/api_eof_socket_ingress.hpp"
#include "thm/network_status_owner.hpp"
#include "thm/snapmaker_status_request.hpp"
#include <cstdio>
#include <cstdlib>
#include <sys/socket.h>
#include <unistd.h>
#include <string>
int candidate_api_fixture() noexcept;
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool v,char const* label){++n;if(!v){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using Q=ApiSocketProgress;
constexpr NetworkIdentity id{1,1};
constexpr SessionToken token{TransportLane::http,id,1,1};
struct Pair{
    int fd[2]{-1,-1};
    Pair(){if(socketpair(AF_UNIX,SOCK_STREAM,0,fd))std::abort();}
    ~Pair(){for(auto f:fd)if(f>=0)close(f);}
    Pair(Pair const&)=delete;Pair& operator=(Pair const&)=delete;
    bool send_all(std::span<std::uint8_t const> bytes){
        while(!bytes.empty()){auto k=send(fd[1],bytes.data(),bytes.size(),MSG_NOSIGNAL);if(k<=0)return false;bytes=bytes.subspan(static_cast<std::size_t>(k));}return true;
    }
};
std::string envelope(){
    std::string result="POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n";
    auto body=encode_web_ui_proof({1,{1},{token,ApiOperation::status,0,5},{}});
    if(!body)std::abort();
    result.append(reinterpret_cast<char const*>(body->bytes.data()),body->size);return result;
}
std::span<std::uint8_t const> bytes(std::string_view s){return {reinterpret_cast<std::uint8_t const*>(s.data()),s.size()};}
void socket_tests(){
    auto wire=envelope();
    for(unsigned scenario=0;scenario<8;++scenario){
        Pair p;NetworkStatusOwner wifi(20);check(wifi.submit({id,1,0,LinkPhase::addressed},0),"network");
        ApiEofSocketIngress in(wifi.port(),p.fd[0],token,5);
        check(in.step(0)==Q::pending&&!in.take_unverified(0),"nonblocking empty");
        auto data=wire;
        if(scenario==1)data.pop_back();
        if(scenario==2)data.push_back('x');
        if(scenario==3)data.assign(257,'x');
        if(scenario==4)data.clear();
        if(scenario==5)data[0]='X';
        if(scenario==6||scenario==7){
            check(p.send_all(bytes(data).first(1))&&in.step(0)==Q::pending,"partial");
            if(scenario==6){check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&in.step(1)==Q::retired&&!in.take_unverified(1),"address retirement");}
            else check(in.step(5)==Q::retired&&!in.take_unverified(5),"exact expiry");
            continue;
        }
        if(!data.empty()){
            check(p.send_all(bytes(data)),"write fixture");
            auto q=in.step(0);
            check(q==(scenario==3?Q::retired:Q::pending)&&!in.take_unverified(0),"no pre-EOF frame");
        }
        check(shutdown(p.fd[1],SHUT_WR)==0,"EOF");
        auto q=in.step(0);
        check(q==((scenario==3||scenario==4)?Q::retired:Q::unverified_frame),"EOF state");
        auto frame=in.take_unverified(0);
        check(frame.has_value()==(scenario==0),"strict HTTP envelope");
        if(frame)check(frame->size==122&&frame->token==token&&frame->bytes[0]==2,"unverified V2 bytes");
        check(!in.take_unverified(0)&&in.step(0)==Q::retired,"one use");
    }
    { // A datagram zero-length receive must never be treated as stream EOF.
        int fds[2]{};if(socketpair(AF_UNIX,SOCK_DGRAM,0,fds))std::abort();
        NetworkStatusOwner wifi(20);check(wifi.submit({id,1,0,LinkPhase::addressed},0),"network");
        ApiEofSocketIngress in(wifi.port(),fds[0],token,5);
        check(in.step(0)==Q::retired&&!in.take_unverified(0),"datagram refused");
        close(fds[0]);close(fds[1]);
        int unconnected=socket(AF_INET,SOCK_STREAM,0);if(unconnected<0)std::abort();
        ApiEofSocketIngress other(wifi.port(),unconnected,token,5);
        check(other.step(0)==Q::retired&&!other.take_unverified(0),"unconnected refused");close(unconnected);
    }
    // Ready frame is not allowed to survive an identity change before take.
    Pair p;NetworkStatusOwner wifi(20);check(wifi.submit({id,1,0,LinkPhase::addressed},0),"network");
    ApiEofSocketIngress in(wifi.port(),p.fd[0],token,5);
    check(p.send_all(bytes(wire))&&in.step(0)==Q::pending&&shutdown(p.fd[1],SHUT_WR)==0&&in.step(0)==Q::unverified_frame,"ready frame");
    check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&!in.take_unverified(1),"stale before consumption");
}
void query_tests(){
    constexpr std::string_view good="01234567-89ab-CDEF-0123-456789abcdef";
    constexpr auto profile=SnapmakerProfile::legacy_printing_only;
    auto p=make_snapmaker_status_request(profile,good);
    check(p&&p->target()=="/api/v1/status?token=01234567-89ab-CDEF-0123-456789abcdef"&&p->port==8080,"legacy query");
    for(std::size_t i=0;i<good.size();++i){
        check(!make_snapmaker_status_request(profile,good.substr(0,i)),"truncation");
        std::string s(good);s[i]='&';check(!make_snapmaker_status_request(profile,s),"injection");
        s=good;s[i]='\r';check(!make_snapmaker_status_request(profile,s),"CR injection");
    }
    check(!make_snapmaker_status_request(profile,std::string(good)+"x")&&!make_snapmaker_status_request(SnapmakerProfile::unconfirmed,good),"scope and size");
}
}
int main(){check(candidate_api_fixture()==0,"same target fixture");query_tests();socket_tests();std::printf("THERMION_CANDIDATE_API_NATIVE %u/%u\n",n-failed,n);return failed?1:0;}
