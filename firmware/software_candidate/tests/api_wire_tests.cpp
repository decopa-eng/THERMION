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
static_assert(api_wire_body_size==signed_api_request_size);
SessionPayload frame(SessionPayload body){
    SessionPayload p{body.token,0,{}};
    auto append=[&](std::uint8_t b){if(p.size>=p.bytes.size())std::abort();p.bytes[p.size++]=b;};
    if(p.token.lane==L::http){
        for(char c:std::string_view("POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n"))append(static_cast<std::uint8_t>(c));
    }else if(p.token.lane==L::mqtt){
        constexpr std::string_view topic="thermion/api/v2";
        auto nbytes=body.size+topic.size()+2;append(0x30);append(static_cast<std::uint8_t>((nbytes%128)|0x80));append(static_cast<std::uint8_t>(nbytes/128));append(0);append(static_cast<std::uint8_t>(topic.size()));
        for(char c:topic)append(static_cast<std::uint8_t>(c));
    }else{
        append(0x82);append(0xfa);for(std::uint8_t v:{std::uint8_t{1},std::uint8_t{2},std::uint8_t{3},std::uint8_t{4}})append(v);
    }
    for(std::size_t i=0;i<body.size;++i)append(p.token.lane==L::websocket?static_cast<std::uint8_t>(body.bytes[i]^p.bytes[2+i%4]):body.bytes[i]);
    return p;
}
std::optional<SessionPayload> decode(SessionPayload const& p){
    switch(p.token.lane){case L::http:return decode_http_api(p);case L::mqtt:return decode_mqtt_api(p);case L::websocket:return decode_websocket_api(p);}return {};
}
template<L lane> void exercise(){
    NetworkStatusOwner wifi(20);NetworkSessionOwner<lane> session(wifi.port());ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    ApiWireInput wire(lane,session.port());SignedApiIngress api(lane,wire.port(),wifi.port(),store.port(),status.port(),modes,5);
    NetworkIdentity id{1,1};SessionToken t{lane,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&session.begin(id,1,10,0)==R::accepted,"session");
    check(store.install({1,key,epoch,id,lane,1,10,true,true},0,true),"local credential");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"local mode");
    auto proof=[&](ApiOperation op){return sign({t,op,op==ApiOperation::stop?modes.view().generation:0,5});};
    auto body=encode_web_ui_proof(proof(ApiOperation::status));check(body.has_value(),"client codec");if(!body)return;
    auto p=frame(*body);auto parsed=decode(p);check(parsed&&parsed->token==t&&parsed->size==body->size&&parsed->bytes==body->bytes,"round trip");
    for(std::size_t i=0;i<p.size;++i){auto q=p;q.size=i;check(!decode(q),"truncated frame");}
    auto q=p;++q.size;check(!decode(q),"trailing byte");q=p;q.size=257;check(!decode(q),"oversize");
    for(unsigned i=0;i<256;++i){q=p;q.bytes[0]=static_cast<std::uint8_t>(i);check(decode(q).has_value()==(i==p.bytes[0]),"first byte domain");}
    q=p;q.token.network.address=0;check(!decode(q),"missing network");
    if constexpr(lane==L::websocket){
        for(unsigned i=0;i<256;++i){q=p;q.bytes[1]=static_cast<std::uint8_t>(i);check(decode(q).has_value()==(i==0xfa),"mask and length domain");}
    }else{
        for(std::size_t i=0;i<p.size-body->size;++i){q=p;q.bytes[i]^=1;check(!decode(q),"mutated framing or route");}
    }
    auto deliver=[&](SessionPayload f,O outcome){f.token=t;check(session.start(t,f.size,5,0)==R::accepted&&session.fragment(t,0,std::span(f.bytes).first(f.size),true,0)==R::complete,"assemble");auto result=api.handle(t,0);check(result.outcome==outcome,"endpoint outcome");check(api.handle(t,0).outcome==O::refused,"single use");check(session.notify(t,true,0)==R::notified,"retire");++t.operation;};
    deliver(*body,O::refused); // no fallback for raw signed application message
    auto next=encode_web_ui_proof(proof(ApiOperation::status));if(!next){check(false,"codec");return;}
    deliver(frame(*next),O::status_available);
    next=encode_web_ui_proof(proof(ApiOperation::stop));if(!next){check(false,"codec");return;}
    q=frame(*next);q.bytes[q.size-1]^=1;deliver(q,O::refused);check(!modes.view().stop_asserted(),"tampered STOP no mutation");
    next=encode_web_ui_proof(proof(ApiOperation::stop));if(!next){check(false,"codec");return;}
    deliver(frame(*next),O::stop_applied_mock);check(modes.view().stop_asserted(),"actual STOP");
    auto invalid=proof(ApiOperation::status);invalid.epoch={};check(!encode_web_ui_proof(invalid),"invalid codec epoch");
    next=encode_web_ui_proof(proof(ApiOperation::status));if(!next){check(false,"codec");return;}
    q=frame(*next);check(session.start(t,q.size,5,0)==R::accepted&&session.fragment(t,0,std::span(q.bytes).first(q.size),true,0)==R::complete,"stale fixture");
    check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&api.handle(t,1).outcome==O::refused,"IP replacement retires frame");
}
}
int main(){exercise<L::http>();exercise<L::mqtt>();exercise<L::websocket>();std::printf("THERMION_SOFTWARE_API_WIRE %u/%u\n",n-failed,n);return failed?1:0;}
