#include "thm/loopback_http.hpp"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string_view>
#include <cerrno>
#include "thm/api_wire.hpp"
#include "thm/signed_api_ingress.hpp"
#include "thm/api_signature_grant.hpp"
#include "thm/api_credential_owner.hpp"
#include "thm/native_api_ingress.hpp"
#include "thm/remote_stop_owner.hpp"
#include "thm/api_mode_status_owner.hpp"
#include "thm/network_session_owner.hpp"
#include "thm/network_status_owner.hpp"
#include <openssl/evp.h>
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using L=TransportLane;using O=ApiOutcome;using R=SessionResult;
// Public RFC 8032 test key; never a production credential.
constexpr AuthKey seed{0x9d,0x61,0xb1,0x9d,0xef,0xfd,0x5a,0x60,0xba,0x84,0x4a,0xf4,0x92,0xec,0x2c,0xc4,0x44,0x49,0xc5,0x69,0x7b,0x32,0x69,0x19,0x70,0x3b,0xac,0x03,0x1c,0xae,0x7f,0x60};
constexpr AuthKey key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
constexpr AuthEpoch epoch{1,2,3};
SignedApiProof sign(ApiRequest r,std::uint64_t generation=1,AuthEpoch e=epoch){
    SignedApiProof p{generation,e,r,{}};auto bytes=encode_auth(p);
    std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    std::size_t size=p.signature.size();
    if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||EVP_DigestSign(ctx.get(),p.signature.data(),&size,bytes.data(),bytes.size())!=1||size!=p.signature.size())std::abort();
    return p;
}
using namespace std::chrono_literals;
struct Fd {int value{-1};~Fd(){if(value>=0)close(value);}Fd()=default;Fd(Fd const&)=delete;Fd& operator=(Fd const&)=delete;};
struct Connection {
    Fd listener,client,server;
    Connection(){
        listener.value=socket(AF_INET,SOCK_STREAM,0);client.value=socket(AF_INET,SOCK_STREAM,0);
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        socklen_t len=sizeof(addr);
        if(listener.value<0||client.value<0||bind(listener.value,reinterpret_cast<sockaddr*>(&addr),len)||listen(listener.value,1)||getsockname(listener.value,reinterpret_cast<sockaddr*>(&addr),&len)||connect(client.value,reinterpret_cast<sockaddr*>(&addr),len))std::abort();
        server.value=accept(listener.value,nullptr,nullptr);if(server.value<0)std::abort();
    }
    void write(std::span<std::uint8_t const> data){while(!data.empty()){auto n=send(client.value,data.data(),data.size(),MSG_NOSIGNAL);if(n<=0)std::abort();data=data.subspan(static_cast<std::size_t>(n));}}
    void finish(){if(shutdown(client.value,SHUT_WR))std::abort();}
    bool response(std::string_view expected){
        if(shutdown(server.value,SHUT_WR))return false;
        std::array<char,128> b{};std::size_t size{};
        while(size<b.size()){
            auto n=recv(client.value,b.data()+size,b.size()-size,0);
            if(n<0&&errno==EINTR)continue;
            if(n<0)return false;
            if(!n)return std::string_view(b.data(),size)==expected;
            size+=static_cast<std::size_t>(n);
        }return false;
    }
};
SessionPayload frame(SessionPayload const& body){
    SessionPayload out{body.token,0,{}};
    for(char c:std::string_view("POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n"))out.bytes[out.size++]=static_cast<std::uint8_t>(c);
    for(std::size_t i=0;i<body.size;++i)out.bytes[out.size++]=body.bytes[i];
    return out;
}
void exercise(){
    NetworkStatusOwner wifi(20);HttpSessionOwner session(wifi.port());ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    struct StatusSource {ApiModeStatusOwner* owner;int close_write{-1};} source{&status};
    ApiStatusPort status_port{&source,[](void* p,std::optional<NetworkTick> now) noexcept{
        auto& s=*static_cast<StatusSource*>(p);
        if(s.close_write>=0){(void)shutdown(s.close_write,SHUT_WR);s.close_write=-1;}
        return s.owner->read(now);
    }};
    ApiWireInput wire(L::http,session.port());SignedApiIngress api(L::http,wire.port(),wifi.port(),store.port(),status_port,modes,5);
    NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&session.begin(id,1,10,0)==R::accepted,"session");
    check(store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"local credential");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"local mode");
    auto request=[&](ApiOperation op){auto body=encode_web_ui_proof(sign({t,op,op==ApiOperation::stop?modes.view().generation:0,5}));if(!body)std::abort();return frame(*body);};
    auto deliver=[&](SessionPayload p,O outcome){Connection c;c.write(std::span(p.bytes).first(1));c.write(std::span(p.bytes).subspan(1,p.size-1));c.finish();auto result=serve_loopback_http(c.server.value,session,api,t,5,0,500ms);check(result.transport==LoopbackResult::replied&&result.outcome==outcome,"socket exchange");check(c.response(outcome==O::refused?"HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n":"HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"),"wire response");++t.operation;};
    auto p=request(ApiOperation::status);deliver(p,O::status_available);
    deliver(p,O::refused); // token changed; old signature cannot authorize it
    p=request(ApiOperation::stop);p.bytes[p.size-1]^=1;deliver(p,O::refused);check(!modes.view().stop_asserted(),"tamper no stop");
    p=request(ApiOperation::stop);--p.size;deliver(p,O::refused);check(!modes.view().stop_asserted(),"truncation no stop");
    p=request(ApiOperation::stop);p.bytes[p.size++]=0;deliver(p,O::refused);check(!modes.view().stop_asserted(),"trailing no stop");
    {Connection c;std::array<std::uint8_t,257> big{};c.write(big);c.finish();check(serve_loopback_http(c.server.value,session,api,t,5,0,500ms).transport==LoopbackResult::refused,"oversize refused");}
    {Connection c;p=request(ApiOperation::stop);c.write(std::span(p.bytes).first(p.size));check(serve_loopback_http(c.server.value,session,api,t,5,0,10ms).transport==LoopbackResult::refused&&!modes.view().stop_asserted(),"no EOF bounded timeout");}
    {Connection c;c.finish();check(serve_loopback_http(c.server.value,session,api,t,5,0,500ms).transport==LoopbackResult::refused,"empty input");}
    check(serve_loopback_http(-1,session,api,t,5,0,500ms).transport==LoopbackResult::refused,"invalid fd");
    int fds[2]{};if(socketpair(AF_UNIX,SOCK_STREAM,0,fds))std::abort();check(serve_loopback_http(fds[0],session,api,t,5,0,500ms).transport==LoopbackResult::refused,"not loopback TCP");close(fds[0]);close(fds[1]);
    {Connection c;check(serve_loopback_http(c.server.value,session,api,t,5,0,0ms).transport==LoopbackResult::refused&&serve_loopback_http(c.server.value,session,api,t,5,0,1001ms).transport==LoopbackResult::refused,"budget bounds");}
    {Connection c;p=request(ApiOperation::status);c.write(std::span(p.bytes).first(p.size));c.finish();
     source.close_write=c.server.value;
     auto result=serve_loopback_http(c.server.value,session,api,t,5,0,500ms);
     check(result.transport==LoopbackResult::reply_failed&&result.outcome==O::status_available,"notification failure distinct from processing");
     Connection retry;retry.write(std::span(p.bytes).first(p.size));retry.finish();
     check(serve_loopback_http(retry.server.value,session,api,t,5,0,500ms).transport==LoopbackResult::refused,"failed reply cannot replay operation");++t.operation;}
    deliver(request(ApiOperation::stop),O::stop_applied_mock);check(modes.view().stop_asserted(),"actual mock stop");
    p=request(ApiOperation::status);check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1),"new IP");
    {Connection c;c.write(std::span(p.bytes).first(p.size));c.finish();check(serve_loopback_http(c.server.value,session,api,t,5,1,500ms).transport==LoopbackResult::refused,"old session denied");}
}
}
int main(){exercise();std::printf("THERMION_SOFTWARE_LOOPBACK_HTTP %u/%u\n",n-failed,n);return failed?1:0;}
