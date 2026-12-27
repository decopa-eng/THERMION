#include "thm/native_api_ingress.hpp"
#include "thm/remote_stop_owner.hpp"
#include "thm/api_mode_status_owner.hpp"
#include "thm/network_session_owner.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool b,char const* l){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",l);}}
using O=ApiOutcome;using R=SessionResult;using L=TransportLane;
SessionPayload encode(ApiRequest r){
    SessionPayload p{r.token,api_request_size,{}};p.bytes[0]=1;p.bytes[1]=static_cast<std::uint8_t>(r.operation);
    auto put=[&](std::size_t at,std::uint64_t v){for(std::size_t i=8;i>0;--i){p.bytes[at+i-1]=static_cast<std::uint8_t>(v);v>>=8U;}};
    put(2,r.mode_generation);put(10,r.expiry);return p;
}
struct GrantFixture {
    std::optional<ApiRequest> exact{};
    NetworkStatusOwner* wifi{};
    bool change_network{};
    unsigned calls{};
    ApiGrantPort port(){return {this,[](void* p,ApiRequest const& r,NetworkTick now) noexcept{
        auto& f=*static_cast<GrantFixture*>(p);++f.calls;
        if(f.change_network){f.change_network=false;(void)f.wifi->submit({{2,1},1,now,LinkPhase::addressed},now);}
        return f.exact==r;
    }};}
};
void parser(){
    ApiRequest r{{L::http,{1,1},1,1},ApiOperation::stop,5,10};auto p=encode(r);
    check(decode_api_request(p)==r,"round trip");
    for(unsigned v=0;v<256;++v){auto q=p;q.bytes[0]=static_cast<std::uint8_t>(v);check(decode_api_request(q).has_value()==(v==1),"version domain");}
    for(unsigned v=0;v<256;++v){auto q=p;q.bytes[1]=static_cast<std::uint8_t>(v);check(decode_api_request(q).has_value()==(v==2),"opcode domain with mode generation");}
    for(std::size_t i=0;i<api_request_size;++i){auto q=p;q.size=i;check(!decode_api_request(q),"truncation");}
    auto q=p;++q.size;check(!decode_api_request(q),"trailing data");q=p;q.size=257;check(!decode_api_request(q),"oversize");
    q=p;q.token.lane=static_cast<L>(255);check(!decode_api_request(q),"invalid lane");
    q=p;q.token.network.address=0;check(!decode_api_request(q),"missing address");
    q=p;q.token.session=0;check(!decode_api_request(q),"missing session");
    q=p;q.token.operation=0;check(!decode_api_request(q),"missing operation");
    r.mode_generation=0;check(!decode_api_request(encode(r)),"STOP generation required");
    r.operation=ApiOperation::status;check(decode_api_request(encode(r))==r,"status canonical");
    r.expiry=0;check(!decode_api_request(encode(r)),"zero expiry");
}
template<L lane> void exercise(){
    NetworkStatusOwner wifi(20);NetworkSessionOwner<lane> session(wifi.port());thm::MockModes modes(7);
    GrantFixture grant;grant.wifi=&wifi;
    RemoteStopOwner stop(modes,wifi.port(),grant.port(),5);ApiModeStatusOwner status(modes,3);
    NativeApiIngress api(lane,session.port(),wifi.port(),grant.port(),status.port(),stop.port(),5);
    NetworkIdentity id{1,1};SessionToken t{lane,id,1,1};
    thm::ModeEvidence ev{0,7,true,true};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&session.begin(id,1,20,0)==R::accepted,"session");
    auto ready=modes.observe(ev);check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,10},ev)==thm::ModeResult::admitted_mock,"local synthetic start");
    check(status.capture(ev),"control capture");auto gen=modes.view().generation;
    auto deliver=[&](ApiRequest r,NetworkTick now,O outcome){
        auto p=encode(r);check(session.start(r.token,p.size,now+1,now)==R::accepted,"start");
        check(session.fragment(r.token,0,std::span(p.bytes).first(p.size),true,now)==R::complete,"assemble");
        auto reply=api.handle(r.token,now);check(reply.outcome==outcome,"API outcome");
        check(api.handle(r.token,now).outcome==O::refused,"one consumption");
        check(session.notify(r.token,false,now)==R::notification_failed,"separate notification");++t.operation;return reply;
    };
    ApiRequest req{t,ApiOperation::status,0,5};
    auto reply=deliver(req,0,O::refused);check(!reply.status,"no unauthenticated data");
    req.token=t;grant.exact=req;reply=deliver(req,0,O::status_available);
    check(reply.status&&reply.status->captured_at==0&&reply.status->mode.generation==gen,"historical snapshot");
    req.token=t;req.expiry=6;grant.exact=req;deliver(req,0,O::refused); // excessive TTL
    req={t,ApiOperation::stop,gen,5};grant.exact.reset();deliver(req,0,O::refused);
    check(modes.view().generation==gen&&!modes.view().stop_asserted(),"no unauthorized mutation");
    req.token=t;auto forged=req;--forged.mode_generation;grant.exact=forged;deliver(req,0,O::refused);
    req.token=t;grant.exact=req;deliver(req,0,O::stop_applied_mock);
    check(modes.view().stop_asserted()&&modes.view().generation!=gen,"actual mode owner stopped");
    check(!stop.submit(req,0),"replay denied by generation");
    req={t,ApiOperation::status,0,5};grant.exact=req;deliver(req,0,O::refused);check(!status.read(0),"invalidated historical snapshot");
    check(status.capture(ev),"fresh capture");req.token=t;grant.exact=req;reply=deliver(req,1,O::status_available);
    check(reply.status&&reply.status->captured_at==0,"read cannot restamp");
    req.token=t;req.expiry=5;grant.exact=req;deliver(req,4,O::refused);check(!status.read(4),"capture age expired");
    req={t,ApiOperation::stop,modes.view().generation,5};grant.exact=req;deliver(req,5,O::refused); // exclusive expiry
    // Local STOP stays independent of network authorization and remote clock.
    gen=modes.view().generation;req={t,ApiOperation::stop,gen,9};grant.exact=req;
    grant.change_network=true;
    auto p=encode(req);check(session.start(t,p.size,7,5)==R::accepted&&session.fragment(t,0,std::span(p.bytes).first(p.size),true,5)==R::complete,"race fixture");
    check(api.handle(t,5).outcome==O::refused&&modes.view().generation==gen,"network change during grant denies");
    check(!stop.submit(req,4)&&!stop.submit(req,6),"remote regressed clock terminal");
    modes.stop();check(modes.view().stop_asserted()&&modes.view().generation!=gen,"independent local STOP");
    check(!status.read({})&&!status.capture({6,7,true,true}),"status clock terminal");
}
void contradictory_status(){
    NetworkStatusOwner wifi(20);HttpSessionOwner session(wifi.port());GrantFixture grant;
    struct StatusFixture {
        ModeStatusSnapshot value{};
        NetworkStatusOwner* wifi{};
        bool change{};
    } source;
    source.wifi=&wifi;
    ApiStatusPort port{&source,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<ModeStatusSnapshot>{
        auto& f=*static_cast<StatusFixture*>(p);
        if(f.change&&now)(void)f.wifi->submit({{2,1},1,*now,LinkPhase::addressed},now);
        return f.value;
    }};
    NativeApiIngress api(L::http,session.port(),wifi.port(),grant.port(),port,{},5);
    NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&session.begin(id,1,10,0)==R::accepted,"status contradiction fixture");
    auto send=[&](O expected){ApiRequest req{t,ApiOperation::status,0,5};grant.exact=req;auto p=encode(req);
        check(session.start(t,p.size,2,0)==R::accepted&&session.fragment(t,0,std::span(p.bytes).first(p.size),true,0)==R::complete,"status fixture message");
        check(api.handle(t,0).outcome==expected,"status consistency");
        if(!source.change)check(session.notify(t,true,0)==R::notified,"retire status fixture");
        ++t.operation;};
    source.value={{thm::MockIntent::stopped,1,true,false,{}},0};send(O::status_available);
    source.value.mode.generation=0;send(O::refused);source.value.mode.generation=1;
    source.value.captured_at=1;send(O::refused);source.value.captured_at=0;
    source.value.mode.intent=static_cast<thm::MockIntent>(255);send(O::refused);
    source.value.mode.intent=thm::MockIntent::stopped;source.value.mode.expires_at=1;send(O::refused);
    source.value.mode.intent=thm::MockIntent::user_fan;source.value.mode.expires_at=0;send(O::refused);
    source.value.mode.expires_at=2;source.value.mode.ready=false;send(O::refused);
    source.value.mode.ready=true;source.value.mode.terminal=true;send(O::refused);
    source.value.mode.terminal=false;send(O::status_available);
    source.change=true;send(O::refused);
}
static_assert(!std::is_copy_constructible_v<RemoteStopOwner>);
static_assert(!std::is_copy_constructible_v<ApiModeStatusOwner>);
}
int main(){parser();contradictory_status();exercise<L::http>();exercise<L::mqtt>();exercise<L::websocket>();std::printf("THERMION_SOFTWARE_NATIVE_API %u/%u\n",n-failed,n);return failed?1:0;}
