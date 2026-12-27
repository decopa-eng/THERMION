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
SessionPayload encode(SignedApiProof const& proof){
    auto const& r=proof.request;SessionPayload p{r.token,signed_api_request_size,{}};
    p.bytes[0]=2;p.bytes[1]=static_cast<std::uint8_t>(r.operation);
    auto put=[&](std::size_t offset,std::uint64_t v){for(std::size_t i=8;i>0;--i){p.bytes[offset+i-1]=static_cast<std::uint8_t>(v);v>>=8U;}};
    put(2,r.mode_generation);put(10,r.expiry);put(18,proof.generation);
    for(std::size_t i=0;i<proof.epoch.size();++i)p.bytes[26+i]=proof.epoch[i];
    for(std::size_t i=0;i<proof.signature.size();++i)p.bytes[58+i]=proof.signature[i];
    return p;
}
void parser(){
    ApiRequest r{{L::http,{1,1},1,1},ApiOperation::status,0,5};auto proof=sign(r);auto p=encode(proof);
    auto decoded=decode_signed_api(p);check(decoded&&decoded->request==r&&decoded->generation==1&&decoded->epoch==epoch&&decoded->signature==proof.signature,"exact decode");
    for(std::size_t i=0;i<signed_api_request_size;++i){auto q=p;q.size=i;check(!decode_signed_api(q),"every truncation");}
    for(unsigned i=0;i<256;++i){auto q=p;q.bytes[0]=static_cast<std::uint8_t>(i);check(decode_signed_api(q).has_value()==(i==2),"version domain");}
    auto q=p;++q.size;check(!decode_signed_api(q),"trailing byte");q=p;q.size=257;check(!decode_signed_api(q),"capacity");
    q=p;for(std::size_t i=18;i<26;++i)q.bytes[i]=0;check(!decode_signed_api(q),"zero generation");
    q=p;for(std::size_t i=26;i<58;++i)q.bytes[i]=0;check(!decode_signed_api(q),"zero epoch");
}
struct NetworkFixture {
    NetworkStatusOwner wifi{20};ApiCredentialOwner* store{};unsigned reads{},revoke_at{};
    NetworkStatusPort port(){return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        auto& f=*static_cast<NetworkFixture*>(p);++f.reads;
        auto v=f.wifi.current(now);if(f.revoke_at==f.reads)(void)f.store->revoke(1,true);return v;
    }};}
};
struct StatusFixture {
    ApiModeStatusOwner* owner{};ApiCredentialOwner* store{};SignedApiIngress* ingress{};SessionToken token{};
    bool revoke{},reenter{};bool reentry_denied{};
    ApiStatusPort port(){return {this,[](void* p,std::optional<NetworkTick> now) noexcept{
        auto& f=*static_cast<StatusFixture*>(p);
        if(f.reenter)f.reentry_denied=f.ingress->handle(f.token,now).outcome==O::refused;
        if(f.revoke)(void)f.store->revoke(1,true);
        return f.owner->read(now);
    }};}
};
template<L lane> void exercise(){
    ApiCredentialOwner store;NetworkFixture network;network.store=&store;
    NetworkSessionOwner<lane> session(network.port());thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    StatusFixture source{&status,&store};
    SignedApiIngress api(lane,session.port(),network.port(),store.port(),source.port(),modes,5);source.ingress=&api;
    NetworkIdentity id{1,1};SessionToken token{lane,id,1,1};
    check(network.wifi.submit({id,1,0,LinkPhase::addressed},0)&&session.begin(id,1,10,0)==R::accepted,"live session");
    ApiCredential cred{1,key,epoch,id,lane,1,10,true,true};check(store.install(cred,0,true),"local credential");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"local mode");
    auto deliver=[&](SessionPayload p,O expected){p.token=token;source.token=token;
        check(session.start(token,p.size,5,0)==R::accepted&&session.fragment(token,0,std::span(p.bytes).first(p.size),true,0)==R::complete,"assemble");
        auto reply=api.handle(token,0);check(reply.outcome==expected,"signed ingress outcome");
        check(api.handle(token,0).outcome==O::refused,"one consumption");
        check(session.notify(token,false,0)==R::notification_failed,"separate notification");++token.operation;return reply;};
    auto req=[&](ApiOperation op=ApiOperation::status){return ApiRequest{token,op,op==ApiOperation::stop?modes.view().generation:0,5};};
    auto p=encode(sign(req()));p.size=18;p.bytes[0]=1;deliver(p,O::refused);
    for(std::size_t i=0;i<64;++i){p=encode(sign(req()));p.bytes[58+i]^=1;deliver(p,O::refused);}
    p=encode(sign(req()));p.bytes[25]^=1;deliver(p,O::refused);
    p=encode(sign(req()));p.bytes[26]^=1;deliver(p,O::refused);
    p=encode(sign(req()));p.bytes[17]^=1;deliver(p,O::refused);
    auto wrong=req();++wrong.token.operation;deliver(encode(sign(wrong)),O::refused);
    wrong=req();wrong.token.lane=lane==L::http?L::mqtt:L::http;deliver(encode(sign(wrong)),O::refused);
    source.reenter=true;auto replay=encode(sign(req()));auto reply=deliver(replay,O::status_available);source.reenter=false;
    check(reply.status&&reply.status->captured_at==0&&source.reentry_denied,"status and reentry denied");
    deliver(replay,O::refused);
    p=encode(sign(req(ApiOperation::stop)));p.bytes[58]^=1;deliver(p,O::refused);check(!modes.view().stop_asserted(),"invalid STOP no mutation");
    deliver(encode(sign(req(ApiOperation::stop))),O::stop_applied_mock);check(modes.view().stop_asserted(),"actual STOP");
    check(status.capture(ev),"fresh local capture");source.revoke=true;
    reply=deliver(encode(sign(req())),O::refused);check(!reply.status&&!store.port().current(),"revocation during status read redacts");
    source.revoke=false;deliver(encode(sign(req())),O::refused);
}
void final_network_revocation(){
    // Each fresh fixture revokes the credential at a different synchronous
    // network callback. No revocation before the STOP mutation may pass.
    for(unsigned offset=1;offset<=7;++offset){
        ApiCredentialOwner store;NetworkFixture network;network.store=&store;HttpSessionOwner session(network.port());
        thm::MockModes modes(7);SignedApiIngress api(L::http,session.port(),network.port(),store.port(),{},modes,5);
        NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
        check(network.wifi.submit({id,1,0,LinkPhase::addressed},0)&&session.begin(id,1,10,0)==R::accepted,"race session");
        check(store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"race credential");
        thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
        check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock,"race local start");
        auto p=encode(sign({t,ApiOperation::stop,modes.view().generation,5}));
        check(session.start(t,p.size,5,0)==R::accepted&&session.fragment(t,0,std::span(p.bytes).first(p.size),true,0)==R::complete,"race assembled");
        network.revoke_at=network.reads+offset;auto result=api.handle(t,0);
        if(!store.port().current())check(result.outcome==O::refused&&!modes.view().stop_asserted(),"revocation before STOP denies");
        else check(result.outcome==O::stop_applied_mock&&modes.view().stop_asserted(),"no revocation before STOP");
    }
}
}
int main(){parser();exercise<L::http>();exercise<L::mqtt>();exercise<L::websocket>();final_network_revocation();std::printf("THERMION_SOFTWARE_SIGNED_API %u/%u\n",n-failed,n);return failed?1:0;}
