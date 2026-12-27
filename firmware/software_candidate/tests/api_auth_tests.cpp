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
struct ProofFixture {
    std::optional<SignedApiProof> proof{};
    ApiCredentialOwner* store{};
    bool revoke{};
    ApiProofSource port(){return {this,[](void* p,ApiRequest const&) noexcept{
        auto& f=*static_cast<ProofFixture*>(p);if(f.revoke){f.revoke=false;(void)f.store->revoke(1,true);}return f.proof;
    }};}
};
constexpr ApiCredential credential{1,key,epoch,{1,1},L::http,1,10,true,true};
constexpr ApiRequest request{{L::http,{1,1},1,1},ApiOperation::status,0,5};
void crypto(){
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;ProofFixture f;f.store=&store;
    ApiSignatureGrant auth(store.port(),f.port(),wifi.port(),5);
    check(wifi.submit({{1,1},1,0,LinkPhase::addressed},0),"network");
    check(!store.install(credential,0,false)&&!store.install(credential,1,true),"local generation gate");
    auto bad=credential;bad.key={};check(!store.install(bad,0,true),"empty key");
    bad=credential;bad.epoch={};check(!store.install(bad,0,true),"empty epoch");
    bad=credential;bad.stop=bad.status=false;check(!store.install(bad,0,true),"empty scope");
    check(!auth.authorize(request,0)&&store.install(credential,0,true),"missing credential");
    check(!auth.authorize(request,0),"missing proof");
    auto valid=sign(request);
    constexpr AuthSignature independent{0x70,0x39,0x09,0xa4,0x05,0x60,0xf4,0xdf,0x53,0x75,0xdc,0x89,0xd2,0xdd,0x44,0x6b,0x13,0x89,0x5e,0xbf,0x6a,0xee,0x38,0x62,0xb4,0xad,0x1b,0x3e,0x9d,0x69,0x05,0x11,0x10,0x76,0xe6,0xfc,0xa9,0x6c,0x27,0x7a,0x5c,0xa5,0xf1,0xbf,0x02,0x4d,0x39,0x95,0xb1,0xba,0xff,0x6a,0x76,0x87,0xfa,0xd2,0xda,0x0b,0x08,0x3e,0x85,0xe6,0xa3,0x05};
    check(valid.signature==independent,"independent canonical signature vector");
    for(std::size_t i=0;i<valid.signature.size();++i){f.proof=valid;f.proof->signature[i]^=1;check(!auth.authorize(request,0),"signature tamper");}
    f.proof=valid;f.proof->epoch[0]^=1;check(!auth.authorize(request,0),"epoch mismatch");
    f.proof=valid;f.proof->generation=2;check(!auth.authorize(request,0),"generation mismatch");
    for(unsigned field=0;field<8;++field){auto r=request;switch(field){case 0:r.token.lane=L::mqtt;break;case 1:++r.token.network.link;break;case 2:++r.token.network.address;break;case 3:++r.token.session;break;case 4:++r.token.operation;break;case 5:r.operation=ApiOperation::stop;break;case 6:++r.mode_generation;break;default:--r.expiry;break;}f.proof=valid;f.proof->request=r;check(!auth.authorize(r,0),"signed field tamper");}
    f.proof=valid;check(auth.authorize(request,0)&&!auth.authorize(request,0),"single use");
    auto next=request;++next.token.operation;f.proof=sign(next);f.revoke=true;
    check(!auth.authorize(next,0)&&!store.port().current(),"revocation during proof read");
    bad=credential;bad.generation=3;bad.epoch[0]=4;bad.stop=false;check(store.install(bad,2,true),"explicit new credential");
    check(!auth.authorize(next,0),"old credential proof");
    auto stop=next;stop.operation=ApiOperation::stop;stop.mode_generation=2;f.proof=sign(stop,3,bad.epoch);check(!auth.authorize(stop,0),"scope denies stop");
    f.proof=sign(next,3,bad.epoch);check(auth.authorize(next,0),"new credential proof");
    check(!store.revoke(3,false)&&!store.revoke(1,true),"revoke authorized only");
    ++next.token.operation;f.proof=sign(next,3,bad.epoch);check(!auth.authorize(next,5),"request expiry");
    check(!auth.authorize(next,4)&&!auth.authorize(next,6),"clock regression terminal");
}
template<L lane> void integration(){
    NetworkStatusOwner wifi(20);NetworkSessionOwner<lane> session(wifi.port());ApiCredentialOwner store;ProofFixture f;
    ApiSignatureGrant auth(store.port(),f.port(),wifi.port(),5);thm::MockModes modes(7);
    RemoteStopOwner stop(modes,wifi.port(),auth.port(),5);ApiModeStatusOwner status(modes,3);
    NativeApiIngress api(lane,session.port(),wifi.port(),auth.port(),status.port(),stop.port(),5);
    check(wifi.submit({{1,1},1,0,LinkPhase::addressed},0)&&session.begin({1,1},1,10,0)==R::accepted,"actual session");
    auto scoped=credential;scoped.lane=lane;check(store.install(scoped,0,true),"credential installation");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"local mode fixture");
    auto r=request;r.token.lane=lane;
    auto send=[&](ApiRequest const& req){std::array<std::uint8_t,18> bytes{1,static_cast<std::uint8_t>(req.operation)};
        auto put=[&](std::size_t offset,std::uint64_t v){for(std::size_t i=8;i>0;--i){bytes[offset+i-1]=static_cast<std::uint8_t>(v);v>>=8U;}};put(2,req.mode_generation);put(10,req.expiry);
        check(session.start(req.token,bytes.size(),5,0)==R::accepted&&session.fragment(req.token,0,bytes,true,0)==R::complete,"assemble request");
        auto reply=api.handle(req.token,0);check(session.notify(req.token,true,0)==R::notified,"retire request");return reply.outcome;};
    f.proof=sign(r);check(send(r)==O::status_available,"signed status actual API");
    ++r.token.operation;r.operation=ApiOperation::stop;r.mode_generation=modes.view().generation;
    f.proof=sign(r);f.proof->signature[0]^=1;check(send(r)==O::refused&&!modes.view().stop_asserted(),"tampered stop denied");
    ++r.token.operation;f.proof=sign(r);check(send(r)==O::stop_applied_mock&&modes.view().stop_asserted(),"signed STOP actual owner");
    check(!auth.authorize(r,0),"direct proof replay refused");
    ++r.token.operation;r.operation=ApiOperation::status;r.mode_generation=0;f.proof=sign(r);
    check(store.revoke(1,true)&&send(r)==O::refused,"revoked credential cannot query");
}
}
int main(){crypto();integration<L::http>();integration<L::mqtt>();integration<L::websocket>();std::printf("THERMION_SOFTWARE_NATIVE_AUTH %u/%u\n",n-failed,n);return failed?1:0;}
