#include "thm/mock_http_session.hpp"
#include "thm/mock_wifi.hpp"
#include <array>
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool v,char const* s){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr HttpSessionPolicy policy{42,10,3};
constexpr auto ok=HttpResult::accepted, ignored=HttpResult::ignored, retired=HttpResult::retired;
constexpr auto connected=HttpEventKind::connected, trust=HttpEventKind::trust_result, app=HttpEventKind::application_ready;
constexpr HttpSessionIdentity first{1,1}, second{1,2}, third{2,3};
constexpr HttpEvent event(HttpSessionIdentity id,std::uint64_t sequence,HttpEventKind kind,PeerVerdict verdict=PeerVerdict::absent,std::uint32_t peer=0){
    return {id,sequence,kind,verdict,peer};
}
bool ready(MockHttpSession& s,HttpSessionIdentity id,Tick t){
    return s.event(event(id,1,connected),id.link,t)==ok&&
           s.event(event(id,2,trust,PeerVerdict::verified,42),id.link,t)==ok&&
           s.event(event(id,3,app),id.link,t)==ok;
}
void unavailable(HttpSessionView v){
    check(!v.transport_connected&&!v.peer_verified&&!v.application_ready,"no ready flags");
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockHttpSession>);
    MockHttpSession s(policy);
    check(s.begin(std::nullopt,0)==HttpResult::unavailable,"no link");
    check(s.begin(0,0)==HttpResult::unavailable,"zero link");
    check(s.begin(1,0)==ok,"begin");
    auto v=s.observe(1,0);
    check(v.identity==first&&v.cleanup_required&&v.deadline==10,"owned identity and deadline");
    unavailable(v);
    check(s.begin(1,0)==HttpResult::rejected,"only one resource");
    check(s.event(event(first,1,connected),1,1)==ok,"transport established");
    v=s.observe(1,1);
    check(v.transport_connected&&!v.peer_verified&&!v.application_ready,"connection not trust");
    check(s.event(event(first,2,trust,PeerVerdict::verified,42),1,2)==ok,"synthetic peer witness");
    v=s.observe(1,2);
    check(v.transport_connected&&v.peer_verified&&!v.application_ready,"trust not app");
    check(s.event(event(first,3,app),1,3)==ok,"application ready");
    check(s.observe(1,3).application_ready,"ready");
    check(s.event(event(first,3,app),1,4)==ignored,"exact duplicate");
    check(s.observe(1,4).deadline==10,"duplicate cannot renew lifetime");
    check(s.event(event(first,2,trust,PeerVerdict::verified,42),1,4)==ignored,"old callback");
    check(s.event(event(first,3,HttpEventKind::failed),1,4)==retired,"conflicting duplicate retires");
    v=s.observe(1,4);unavailable(v);
    check(v.cleanup_required&&v.phase==HttpPhase::retiring&&!v.deadline,"retained ownership");
    check(s.begin(1,4)==HttpResult::rejected,"no begin before release");
    check(s.cleanup_complete(second,1,4)==ignored,"wrong ack");
    check(s.cleanup_complete(first,1,4)==ok,"release once");
    check(s.cleanup_complete(first,1,4)==ignored,"duplicate ack");
    check(s.begin(1,4)==ok&&s.observe(1,4).identity==second,"new session same link");
    check(s.event(event(first,4,app),1,5)==ignored,"retired session callback");
    check(ready(s,second,5),"second ready");
    v=s.observe(std::nullopt,6);unavailable(v);
    check(v.phase==HttpPhase::retiring&&v.cleanup_required,"link loss retires");
    check(s.cleanup_complete(second,1,6)==ok,"release even with stale link");
    check(s.begin(1,6)==HttpResult::unavailable,"lost link token cannot resurrect");
    check(s.begin(2,6)==ok&&s.observe(2,6).identity==third,"new link identity");
    check(ready(s,third,7),"third ready");
    check(s.observe(2,16).phase==HttpPhase::retiring,"inclusive lifetime");
    check(s.cleanup_complete(third,2,16)==ok,"expired cleanup");
    check(s.begin(2,16)==HttpResult::unavailable&&s.observe(2,16).phase==HttpPhase::faulted,"finite session budget");
    for(auto verdict:{PeerVerdict::absent,PeerVerdict::rejected,static_cast<PeerVerdict>(255)}){
        MockHttpSession x(policy);check(x.begin(1,0)==ok,"bad trust start");
        check(x.event(event(first,1,connected),1,0)==ok,"bad trust connect");
        check(x.event(event(first,2,trust,verdict,42),1,1)==retired,"invalid trust retires");
        unavailable(x.observe(1,1));
    }
    MockHttpSession peer(policy);check(peer.begin(1,0)==ok,"wrong peer start");
    check(peer.event(event(first,1,connected),1,0)==ok,"wrong peer connect");
    check(peer.event(event(first,2,trust,PeerVerdict::verified,43),1,1)==retired,"wrong peer");
    MockHttpSession order(policy);check(order.begin(1,0)==ok,"order start");
    check(order.event(event(first,1,app),1,1)==retired,"no app before trust");
    MockHttpSession gap(policy);check(gap.begin(1,0)==ok,"gap start");
    check(gap.event(event(first,2,connected),1,1)==retired,"gap retires");
    MockHttpSession zero(policy);check(zero.begin(1,0)==ok,"zero start");
    check(zero.event(event(first,0,connected),1,1)==retired,"zero sequence");
    MockHttpSession malformed(policy);check(malformed.begin(1,0)==ok,"malformed start");
    check(malformed.event(event(first,1,static_cast<HttpEventKind>(255)),1,1)==retired,"unknown event");
    MockHttpSession injected(policy);check(injected.begin(1,0)==ok,"injected start");
    check(injected.event(event(first,1,connected,PeerVerdict::verified,42),1,1)==retired,"trust not accepted on connect");
    MockHttpSession late(policy);check(late.begin(1,0)==ok,"late start");
    check(late.event(event(first,1,connected),1,10)==retired,"callback cannot bypass timeout");
    MockHttpSession rotation(policy);check(rotation.begin(1,0)==ok&&ready(rotation,first,1),"rotation setup");
    check(rotation.event(event(first,4,app),2,2)==retired,"link changes before callback");
    check(rotation.cleanup_complete(first,2,2)==ok,"rotated resource cleanup");
    check(rotation.begin(1,2)==HttpResult::unavailable,"regressed link invalidates observation");
    check(rotation.begin(2,2)==HttpResult::unavailable,"equal token not resurrected after regression");
    check(rotation.begin(3,2)==ok,"strictly newer link");
    MockHttpSession clock(policy);check(clock.begin(1,10)==ok&&ready(clock,first,11),"clock setup");
    check(clock.cleanup_complete(first,1,9)==ignored,"premature ack clock fault");
    v=clock.observe(1,12);unavailable(v);
    check(v.phase==HttpPhase::retiring&&v.cleanup_required,"clock fault retains ownership");
    check(clock.cleanup_complete(first,1,12)==ok&&clock.observe(1,12).phase==HttpPhase::faulted,"cleanup on clock fault");
    constexpr auto max=std::numeric_limits<Tick>::max();
    MockHttpSession overflow(policy);check(overflow.begin(1,max-9)==HttpResult::unavailable,"deadline overflow");
    check(!overflow.observe(1,max).cleanup_required,"no phantom resource");
    MockHttpSession cancel(policy);check(cancel.begin(1,0)==ok,"cancel setup");
    cancel.cancel();cancel.cancel();
    check(cancel.cleanup_complete(first,1,1)==ok&&cancel.begin(1,1)==ok,"explicit new session after cancel");
    // Actual Wi-Fi fixture supplies live token at every call; no cross-module
    // private dependency and no cached view used for a later operation.
    MockWifi wifi({10,2,3,3});MockHttpSession live(policy);
    check(wifi.start(0)==LinkResult::accepted,"wifi start");
    check(wifi.event({1,1,LinkEventKind::associated},1)==LinkResult::accepted,"wifi associated");
    check(live.begin(wifi.view().link_token,1)==HttpResult::unavailable,"association not link");
    check(wifi.event({1,2,LinkEventKind::ip_ready},2)==LinkResult::accepted,"wifi IP");
    check(live.begin(wifi.view().link_token,2)==ok,"live link begin");
    check(live.event(event(first,1,connected),wifi.view().link_token,2)==ok,"live connect");
    check(live.event(event(first,2,trust,PeerVerdict::verified,42),wifi.view().link_token,2)==ok,"live trust");
    check(live.event(event(first,3,app),wifi.view().link_token,2)==ok,"live app");
    wifi.notify_loss();
    v=live.observe(wifi.view().link_token,3);unavailable(v);
    check(v.phase==HttpPhase::retiring,"live loss invalidates");
    check(wifi.cleanup_complete(1,3)==LinkResult::accepted&&wifi.poll(5)==LinkResult::accepted,"wifi retry");
    check(wifi.event({2,1,LinkEventKind::associated},5)==LinkResult::accepted&&wifi.event({2,2,LinkEventKind::ip_ready},5)==LinkResult::accepted,"wifi new link");
    check(live.begin(wifi.view().link_token,5)==HttpResult::rejected,"new link cannot reclaim old session resource");
    check(live.cleanup_complete(first,wifi.view().link_token,5)==ok,"live cleanup");
    check(live.begin(wifi.view().link_token,5)==ok,"new link new session");
    v=live.observe(wifi.view().link_token,5);
    check(v.identity==HttpSessionIdentity{2,2},"new composite identity");
    unavailable(v);
    // Reconstruct exact accepted event semantics at every phase, with
    // full-width external sequence and link identifiers.
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    constexpr HttpSessionIdentity wide_id{wide,1};
    MockHttpSession compact(policy);
    check(compact.begin(wide,0)==ok,"wide link");
    check(compact.event(event(wide_id,1,connected),wide,0)==ok,"wide connected");
    check(compact.event(event(wide_id,1,connected),wide,0)==ignored,"exact connected replay");
    check(compact.event(event(wide_id,2,trust,PeerVerdict::verified,42),wide,0)==ok,"wide verified");
    check(compact.event(event(wide_id,2,trust,PeerVerdict::verified,42),wide,0)==ignored,"exact trust replay");
    check(compact.event(event(wide_id,2,trust,PeerVerdict::verified,43),wide,0)==retired,"conflicting trust replay");
    check(compact.cleanup_complete(first,wide,0)==ignored,"narrow cleanup cannot alias");
    check(compact.cleanup_complete(wide_id,wide,0)==ok,"wide cleanup");
    constexpr HttpSessionIdentity wide_next{wide,2};
    check(compact.begin(wide,0)==ok&&ready(compact,wide_next,0),"fresh wide session");
    check(compact.event(event(wide_next,3,app),wide,0)==ignored,"exact ready replay");
    check(compact.event(event(wide_id,3,app),wide,0)==ignored,"old generation ignored");
    check(compact.event(event(wide_next,wide,app),wide,0)==retired,"wide sequence cannot alias");
    // Check the complete phase/sequence/event matrix against the prior
    // full-width subtraction predicate, including replay semantics.
    constexpr std::array<std::uint64_t,9> sequences{
        0,1,2,3,4,5,std::uint64_t{1}<<32,wide,max};
    constexpr std::array<HttpEvent,5> kinds{
        event(first,0,connected),event(first,0,trust,PeerVerdict::verified,42),
        event(first,0,app),event(first,0,trust,PeerVerdict::verified,43),
        event(first,0,HttpEventKind::failed)};
    constexpr std::array<HttpPhase,4> phases{HttpPhase::connecting,HttpPhase::connected,
        HttpPhase::peer_verified,HttpPhase::application_ready};
    unsigned cases{};
    for(std::uint32_t phase=0;phase<phases.size();++phase){
        for(auto sequence:sequences){
            for(std::size_t kind=0;kind<kinds.size();++kind){
                MockHttpSession x(policy);
                check(x.begin(1,0)==ok,"phase matrix start");
                for(std::uint32_t i=0;i<phase;++i){
                    auto prefix=kinds[i];prefix.sequence=i+1U;
                    check(x.event(prefix,1,0)==ok,"phase matrix prefix");
                }
                auto candidate=kinds[kind];candidate.sequence=sequence;
                auto expected=retired;
                auto next=phases[phase];
                if(sequence&&sequence<phase)expected=ignored;
                else if(phase&&sequence==phase){
                    if(kind==phase-1U)expected=ignored;
                }else if(sequence&&sequence-static_cast<std::uint64_t>(phase)==1&&
                         phase<3U&&kind==phase){
                    expected=ok;next=phases[phase+1U];
                }
                if(expected==retired)next=HttpPhase::retiring;
                check(x.event(candidate,1,0)==expected,"phase matrix exact result");
                auto const state=x.observe(1,0);
                check(state.phase==next&&state.identity==first&&state.cleanup_required,
                      "phase matrix ownership and phase");
                check(expected==retired?!state.deadline:state.deadline==10,
                      "phase matrix deadline");
                check(state.transport_connected==(next==HttpPhase::connected||
                      next==HttpPhase::peer_verified||next==HttpPhase::application_ready)&&
                      state.peer_verified==(next==HttpPhase::peer_verified||
                      next==HttpPhase::application_ready)&&
                      state.application_ready==(next==HttpPhase::application_ready),
                      "phase matrix readiness");
                ++cases;
            }
        }
    }
    check(cases==180,"phase matrix inventory");
    std::printf("THERMION_HTTP_SESSION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
