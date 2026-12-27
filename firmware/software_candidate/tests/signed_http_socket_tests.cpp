#include "thm/signed_http_socket_owner.hpp"
#include "thm/api_wire.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <string>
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

using P=SignedSocketProgress;
struct Pair {
    int fd[2]{-1,-1};
    Pair(){if(socketpair(AF_UNIX,SOCK_STREAM,0,fd))std::abort();}
    ~Pair(){for(auto f:fd)if(f>=0)close(f);}
    Pair(Pair const&)=delete;Pair& operator=(Pair const&)=delete;
    bool send_bytes(std::string_view bytes){
        while(!bytes.empty()){auto n=send(fd[1],bytes.data(),bytes.size(),MSG_NOSIGNAL);if(n<=0)return false;bytes.remove_prefix(static_cast<std::size_t>(n));}
        return true;
    }
};
std::string frame(SignedApiProof const& proof){
    auto body=encode_web_ui_proof(proof);if(!body)std::abort();
    std::string s="POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n";
    s.append(reinterpret_cast<char const*>(body->bytes.data()),body->size);return s;
}
struct StatusFixture {
    ApiModeStatusOwner& status;ApiCredentialOwner& credentials;SignedHttpSocketOwner* owner{};
    bool revoke{},reentry{},reentry_denied{};
    ApiStatusPort port(){return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        auto& f=*static_cast<StatusFixture*>(p);
        if(f.reentry)f.reentry_denied=f.owner->step(now).progress==P::refused&&!f.owner->cancel();
        if(f.revoke)(void)f.credentials.revoke(1,true);
        return f.status.read(now);
    }};}
};
void exercise(){
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    StatusFixture fixture{status,store};
    SignedHttpSocketOwner owner(wifi.port(),store.port(),fixture.port(),modes,5);fixture.owner=&owner;
    NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0),"address");
    check(store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"credential");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"local intent");
    auto request=[&](ApiOperation op=ApiOperation::status){return ApiRequest{t,op,op==ApiOperation::stop?modes.view().generation:0,5};};
    auto deliver=[&](std::string const& bytes,O expected){
        Pair socket;check(owner.begin(socket.fd[0],t,5,0),"fresh socket");
        check(!owner.begin(socket.fd[0],t,5,0),"no nested begin");
        check(owner.step(0).progress==P::pending,"no bytes");
        check(socket.send_bytes(std::string_view(bytes).substr(0,1))&&owner.step(0).progress==P::pending,"partial");
        check(socket.send_bytes(std::string_view(bytes).substr(1))&&owner.step(0).progress==P::pending,"no pre EOF result");
        check(shutdown(socket.fd[1],SHUT_WR)==0,"half close");
        auto result=owner.step(0);check(result.progress==P::finished&&result.reply.outcome==expected,"signed outcome");
        check(owner.step(0).progress==P::refused&&!owner.begin(socket.fd[0],t,5,0),"no repeat");
        ++t.operation;return result.reply;
    };
    auto signed_status=sign(request());auto valid=frame(signed_status);
    fixture.reentry=true;auto result=deliver(valid,O::status_available);fixture.reentry=false;
    check(result.status&&fixture.reentry_denied,"actual status and reentry denied");
    deliver(valid,O::refused); // old signature bound to previous operation
    for(std::size_t i=0;i<64;++i){auto proof=sign(request());proof.signature[i]^=1;deliver(frame(proof),O::refused);}
    auto bad=sign(request(ApiOperation::stop));bad.signature[0]^=1;
    deliver(frame(bad),O::refused);check(!modes.view().stop_asserted(),"bad STOP cannot mutate");
    auto wrong=request();++wrong.token.operation;deliver(frame(sign(wrong)),O::refused);
    deliver(frame(sign(request()))+"x",O::refused);
    deliver(frame(sign(request(ApiOperation::stop))),O::stop_applied_mock);
    check(modes.view().stop_asserted(),"actual mock STOP");
    check(status.capture(ev),"local status capture");
    fixture.revoke=true;result=deliver(frame(sign(request())),O::refused);
    check(!result.status&&!store.port().current(),"status revoked");
    fixture.revoke=false;deliver(frame(sign(request())),O::refused);
    Pair socket;
    check(owner.begin(socket.fd[0],t,5,0)&&owner.cancel()&&!owner.begin(socket.fd[0],t,5,0),"cancel burns operation");
    ++t.operation;
    check(owner.begin(socket.fd[0],t,5,0)&&wifi.submit({{1,2},2,1,LinkPhase::addressed},1),"identity change");
    check(owner.step(1).reply.outcome==O::refused&&!owner.begin(socket.fd[0],t,5,1),"retire old identity");
    t.network={1,2};++t.operation;check(!owner.begin(socket.fd[0],t,5,1),"same session cannot migrate identity");
    t.session=2;t.operation=1;
    check(owner.begin(socket.fd[0],t,5,1)&&owner.step(5).reply.outcome==O::refused,"exclusive expiry");
    check(owner.step(4).progress==P::refused&&!owner.begin(socket.fd[0],{L::http,{1,2},3,1},10,6),"terminal clock regression");
}
}
int main(){exercise();std::printf("THERMION_SOFTWARE_SIGNED_HTTP_SOCKET %u/%u\n",n-failed,n);return failed?1:0;}
