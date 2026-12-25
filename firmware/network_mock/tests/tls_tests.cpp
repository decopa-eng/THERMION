#include "thm/mock_tls_policy.hpp"
#include "thm/mock_wifi.hpp"
#include "thm/mock_http_session.hpp"
#include "thm/mock_mqtt.hpp"
#include "thm/mock_websocket.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* s){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr TrustPolicy policy{{TrustRule{42,11},TrustRule{43,12},TrustRule{44,13}},7,5};
constexpr TrustScope http{TrustTransport::http,1,1},mqtt{TrustTransport::mqtt,1,1},ws{TrustTransport::websocket,1,1};
constexpr auto verified=TrustStatus::verified_fixture,denied=TrustStatus::denied,stale=TrustStatus::stale;
TrustEvidence good(TrustChallenge c,std::uint32_t peer=42,std::uint32_t anchor=11){
    return {c,peer,anchor,true,true,true,true};
}
void no_grant(TrustDecision d){check(d.status!=verified&&!d.scope&&!d.peer,"no positive scope on failure");}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockTlsPolicy>);
    MockTlsPolicy p(policy);
    check(!p.begin(http,std::nullopt,0),"no link");
    check(!p.begin({TrustTransport::http,0,1},1,0),"zero scope link");
    check(!p.begin({TrustTransport::http,1,0},1,0),"zero session");
    check(!p.begin({static_cast<TrustTransport>(255),1,1},1,0),"unknown lane");
    auto h=p.begin(http,1,0),m=p.begin(mqtt,1,0),w=p.begin(ws,1,0);
    check(h&&m&&w,"three independent challenges");
    if(!h||!m||!w)return 1;
    check(h->nonce!=m->nonce&&m->nonce!=w->nonce&&h->deadline==5&&h->policy_revision==7,"correlation");
    check(!p.begin(http,1,0),"no duplicate challenge");
    auto swapped=good(*h);swapped.challenge.scope=mqtt;
    check(p.evaluate(swapped,1,0).status==stale,"cross-lane proof rejected");
    auto d=p.evaluate(good(*h),1,1);
    check(d.status==verified&&d.scope==http&&d.peer==42,"exact fixture verdict");
    no_grant(p.evaluate(good(*h),1,1));
    check(p.evaluate(good(*m,43,12),1,1).status==verified,"mqtt independent");
    check(p.evaluate(good(*w,44,13),1,1).status==verified,"ws independent");
    check(!p.begin(http,1,1),"consumed scope cannot renew");
    for(unsigned scenario=0;scenario<6;++scenario){
        MockTlsPolicy x(policy);auto c=x.begin(http,1,0);check(c.has_value(),"negative challenge");
        if(!c)return 1;
        auto e=good(*c);
        if(scenario==0)e.peer=43;
        if(scenario==1)e.anchor=12;
        if(scenario==2)e.chain_verified=false;
        if(scenario==3)e.name_verified=false;
        if(scenario==4)e.validity_verified=false;
        if(scenario==5)e.secure_transport=false;
        auto result=x.evaluate(e,1,0);
        check(result.status==denied,"negative verdict");no_grant(result);
        check(x.evaluate(good(*c),1,0).status==stale,"denial consumes challenge");
    }
    MockTlsPolicy correlation(policy);auto c=correlation.begin(http,1,0);check(c.has_value(),"correlation setup");if(!c)return 1;
    for(unsigned scenario=0;scenario<4;++scenario){
        auto e=good(*c);
        if(scenario==0)++e.challenge.nonce;
        if(scenario==1)++e.challenge.policy_revision;
        if(scenario==2)++e.challenge.deadline;
        if(scenario==3)++e.challenge.scope.session;
        check(correlation.evaluate(e,1,0).status==stale,"wrong correlation");
    }
    check(correlation.evaluate(good(*c),1,4).status==verified,"mismatch does not consume matching proof");
    MockTlsPolicy expiry(policy);c=expiry.begin(http,1,0);check(c.has_value(),"expiry setup");if(!c)return 1;
    check(expiry.evaluate(good(*c),1,5).status==stale,"inclusive expiry");
    check(!expiry.begin(http,1,5),"expired scope cannot renew");
    MockTlsPolicy replace(policy);c=replace.begin(http,1,0);auto newer=replace.begin({TrustTransport::http,1,2},1,0);
    check(c&&newer,"superseded challenge");if(!c||!newer)return 1;
    replace.cancel(http,1,0);
    check(replace.evaluate(good(*c),1,0).status==stale,"old cancel and evidence");
    check(replace.evaluate(good(*newer),1,0).status==verified,"new proof unaffected");
    MockTlsPolicy loss(policy);c=loss.begin(http,1,0);check(c.has_value(),"loss setup");if(!c)return 1;
    no_grant(loss.evaluate(good(*c),std::nullopt,1));
    check(!loss.begin({TrustTransport::http,1,2},1,1),"lost link cannot resurrect");
    newer=loss.begin({TrustTransport::http,2,2},2,1);check(newer.has_value(),"new link challenge");if(!newer)return 1;
    check(loss.evaluate(good(*c),2,1).status==stale,"old evidence on new link");
    check(loss.evaluate(good(*newer),2,1).status==verified,"new scope");
    MockTlsPolicy cancelled(policy);c=cancelled.begin(http,1,0);check(c.has_value(),"cancel setup");if(!c)return 1;
    cancelled.cancel(http,1,0);check(cancelled.evaluate(good(*c),1,0).status==stale,"cancel");
    check(!cancelled.begin(http,1,0),"cancelled scope cannot renew");
    MockTlsPolicy clock(policy);c=clock.begin(http,1,2);check(c.has_value(),"clock setup");if(!c)return 1;
    no_grant(clock.evaluate(good(*c),1,1));check(!clock.begin({TrustTransport::http,2,2},2,3),"clock fault latched");
    MockTlsPolicy revoke(policy);c=revoke.begin(http,1,0);check(c.has_value(),"revoke setup");if(!c)return 1;
    revoke.revoke_all();no_grant(revoke.evaluate(good(*c),1,0));check(!revoke.begin(mqtt,1,0),"policy retired");
    MockTlsPolicy overflow(policy);check(!overflow.begin(http,1,std::numeric_limits<Tick>::max()-1),"deadline overflow");
    check(!overflow.begin(mqtt,1,std::numeric_limits<Tick>::max()),"overflow latched");
    for(unsigned i=0;i<4;++i){
        auto bad=policy;
        if(i==0) {bad.revision=0;}
        if(i==1) {bad.challenge_lifetime=0;}
        if(i==2) {bad.rules[1].anchor=0;}
        if(i==3) {bad.rules[2].peer=0;}
        MockTlsPolicy x(bad);check(!x.begin(http,1,0),"invalid policy");
    }
    // Test-only composition supplies current tokens and maps one-time
    // synthetic trust results to each existing transport's peer step.
    MockWifi wifi({10,2,3,3});MockTlsPolicy tls(policy);
    MockHttpSession hs({42,20,3});MockMqtt ms({20,3,4,43});MockWebSocket zs({20,5,3,64,44});
    check(wifi.start(0)==LinkResult::accepted&&wifi.event({1,1,LinkEventKind::associated},0)==LinkResult::accepted&&wifi.event({1,2,LinkEventKind::ip_ready},0)==LinkResult::accepted,"composition link");
    auto link=[&](){return wifi.view().link_token;};
    check(hs.begin(link(),0)==HttpResult::accepted&&ms.begin(link(),0)==MqttResult::accepted&&zs.begin(link(),0)==WsResult::accepted,"three transport owners");
    check(hs.event({{1,1},1,HttpEventKind::connected},link(),0)==HttpResult::accepted&&
          ms.step({1,1},MqttStep::connected,0,link(),0)==MqttResult::accepted&&
          zs.step({1,1},WsStep::connected,0,link(),0)==WsResult::accepted,"connected only");
    h=tls.begin(http,link(),0);m=tls.begin(mqtt,link(),0);w=tls.begin(ws,link(),0);
    check(h&&m&&w,"three live challenges");if(!h||!m||!w)return 1;
    auto hd=tls.evaluate(good(*h),link(),0),md=tls.evaluate(good(*m,43,12),link(),0);
    check(hd.status==verified&&hd.scope==http&&md.status==verified&&md.scope==mqtt,"scoped fixture verdicts");
    check(hs.event({{1,1},2,HttpEventKind::trust_result,PeerVerdict::verified,hd.peer},link(),0)==HttpResult::accepted&&
          hs.event({{1,1},3,HttpEventKind::application_ready},link(),0)==HttpResult::accepted,"http ready");
    check(ms.step({1,1},MqttStep::peer_verified,md.peer,link(),0)==MqttResult::accepted&&ms.step({1,1},MqttStep::ready,0,link(),0)==MqttResult::accepted,"mqtt ready");
    check(zs.observe(link(),0).phase==WsPhase::connected,"ws no inferred trust");
    wifi.notify_loss();
    no_grant(tls.evaluate(good(*w,44,13),link(),1));
    check(hs.observe(link(),1).phase==HttpPhase::retiring&&ms.observe(link(),1).phase==MqttPhase::retiring&&zs.observe(link(),1).phase==WsPhase::retiring,"link loss retires all owners");
    check(hs.cleanup_complete({1,1},link(),1)==HttpResult::accepted&&ms.cleanup_complete({1,1},link(),1)==MqttResult::accepted&&zs.cleanup_complete({1,1},link(),1)==WsResult::accepted,"independent cleanup");
    // Reconnect cannot reuse a challenge from a retired connection.
    check(wifi.cleanup_complete(1,1)==LinkResult::accepted&&wifi.poll(3)==LinkResult::accepted,"wifi retry");
    check(wifi.event({2,1,LinkEventKind::associated},3)==LinkResult::accepted&&
          wifi.event({2,2,LinkEventKind::ip_ready},3)==LinkResult::accepted,"new link");
    check(hs.begin(link(),3)==HttpResult::accepted&&ms.begin(link(),3)==MqttResult::accepted&&
          zs.begin(link(),3)==WsResult::accepted,"new transport generations");
    check(hs.event({{2,2},1,HttpEventKind::connected},link(),3)==HttpResult::accepted&&
          ms.step({2,2},MqttStep::connected,0,link(),3)==MqttResult::accepted&&
          zs.step({2,2},WsStep::connected,0,link(),3)==WsResult::accepted,"new connected");
    constexpr TrustScope http2{TrustTransport::http,2,2},mqtt2{TrustTransport::mqtt,2,2},ws2{TrustTransport::websocket,2,2};
    auto h2=tls.begin(http2,link(),3),m2=tls.begin(mqtt2,link(),3),w2=tls.begin(ws2,link(),3);
    check(h2&&m2&&w2,"new scoped challenges");
    if(!h2||!m2||!w2)return 1;
    no_grant(tls.evaluate(good(*w,44,13),link(),3));
    hd=tls.evaluate(good(*h2),link(),3);
    md=tls.evaluate(good(*m2,43,12),link(),3);
    auto wd=tls.evaluate(good(*w2,44,13),link(),3);
    check(hd.status==verified&&hd.scope==http2&&md.status==verified&&md.scope==mqtt2&&
          wd.status==verified&&wd.scope==ws2,"new scoped decisions");
    check(hs.event({{2,2},2,HttpEventKind::trust_result,PeerVerdict::verified,hd.peer},link(),3)==HttpResult::accepted&&
          hs.event({{2,2},3,HttpEventKind::application_ready},link(),3)==HttpResult::accepted,"new http ready");
    check(ms.step({2,2},MqttStep::peer_verified,md.peer,link(),3)==MqttResult::accepted&&
          ms.step({2,2},MqttStep::ready,0,link(),3)==MqttResult::accepted,"new mqtt ready");
    check(zs.step({2,2},WsStep::peer_verified,wd.peer,link(),3)==WsResult::accepted&&
          zs.step({2,2},WsStep::ready,0,link(),3)==WsResult::accepted,"new ws ready");
    // A policy revocation is a composition responsibility, not an automatic
    // cross-module dependency. Historical results are not revocable leases.
    tls.revoke_all();hs.cancel();ms.cancel();zs.cancel();
    check(!tls.begin({TrustTransport::http,2,3},link(),3),"revoked policy unavailable");
    check(hs.observe(link(),3).phase==HttpPhase::retiring&&ms.observe(link(),3).phase==MqttPhase::retiring&&
          zs.observe(link(),3).phase==WsPhase::retiring,"explicit composition retirement");
    check(hs.cleanup_complete({2,2},link(),3)==HttpResult::accepted&&ms.cleanup_complete({2,2},link(),3)==MqttResult::accepted&&
          zs.cleanup_complete({2,2},link(),3)==WsResult::accepted,"revocation cleanup");
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    constexpr TrustScope wide_http{TrustTransport::http,wide,wide};
    constexpr TrustScope wide_mqtt{TrustTransport::mqtt,wide,wide};
    MockTlsPolicy compact(policy);
    auto ch=compact.begin(wide_http,wide,0),cm=compact.begin(wide_mqtt,wide,0);
    check(ch&&cm,"compact full-width challenges");
    if(!ch||!cm)return 1;
    check(ch->scope==wide_http&&cm->scope==wide_mqtt&&ch->nonce!=cm->nonce&&ch->policy_revision==policy.revision,"complete public identities reconstructed");
    auto narrow=good(*ch);narrow.challenge.scope.session=1;
    check(compact.evaluate(narrow,wide,0).status==stale,"narrow session not aliased");
    narrow=good(*ch);narrow.challenge.scope.link=1;
    check(compact.evaluate(narrow,wide,0).status==stale,"narrow link not aliased");
    narrow=good(*ch);narrow.challenge.nonce+=std::uint64_t{1}<<32;
    check(compact.evaluate(narrow,wide,0).status==stale,"wide nonce mismatch");
    compact.cancel({TrustTransport::http,wide,1},wide,0);
    check(compact.evaluate(good(*ch),wide,0).status==verified,"narrow cancel cannot alias");
    check(compact.evaluate(good(*cm,43,12),wide,0).status==verified,"other lane unaffected");
    check(compact.evaluate(good(*ch),wide,0).status==stale,"zero pending sentinel cannot replay");
    auto next=compact.begin({TrustTransport::http,wide,wide+1},wide,0);
    check(next&&next->nonce>ch->nonce,"next compact identity");
    if(!next)return 1;
    compact.cancel(next->scope,wide,0);
    check(compact.evaluate(good(*next),wide,0).status==stale,"cancel clears nonce");
    std::printf("THERMION_TLS_MOCK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
