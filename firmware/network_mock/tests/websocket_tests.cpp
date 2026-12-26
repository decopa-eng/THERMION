#include "thm/mock_websocket.hpp"
#include "thm/mock_wifi.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* s){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr WsPolicy policy{20,5,3,64,42};
constexpr auto ok=WsResult::accepted,retired=WsResult::retired,ignored=WsResult::ignored,control=WsResult::control_observed;
constexpr WsSessionId s1{1,1},s2{2,2};
constexpr std::array<std::uint8_t,2> a{1,2},b{3,4};
bool ready(MockWebSocket& w,WsSessionId id,Tick t){
    return w.begin(id.link,t)==ok&&w.step(id,WsStep::connected,0,id.link,t)==ok&&
        w.step(id,WsStep::peer_verified,42,id.link,t)==ok&&w.step(id,WsStep::ready,0,id.link,t)==ok;
}
void empty_retired(WsView v){
    check(v.phase==WsPhase::retiring&&v.cleanup_required,"retired ownership");
    check(!v.partial&&!v.complete&&!v.received&&!v.message_deadline&&!v.session_deadline,"retirement clears data");
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockWebSocket>);
    MockWebSocket w(policy);
    check(w.begin(std::nullopt,0)==WsResult::unavailable,"no link");
    check(w.begin(1,0)==ok,"begin");
    check(w.frame(s1,1,WsKind::binary,true,a,1,0)==WsResult::rejected,"no data before ready");
    check(w.step(s1,WsStep::connected,0,1,0)==ok,"connected");
    check(w.step(s1,WsStep::peer_verified,42,1,0)==ok,"synthetic peer");
    check(w.step(s1,WsStep::ready,0,1,0)==ok,"ready");
    check(w.frame(s1,1,WsKind::binary,false,a,1,1)==ok,"first fragment");
    check(w.observe(1,1).message_deadline==6&&!w.take(s1,1,1),"partial not exposed");
    check(w.frame(s1,2,WsKind::ping,true,{},1,2)==control,"interleaved ping");
    check(w.frame(s1,3,WsKind::pong,true,b,1,2)==control,"interleaved pong");
    check(w.observe(1,2).message_deadline==6&&w.observe(1,2).received==2,"control no renewal or body change");
    check(w.frame(s1,4,WsKind::continuation,true,b,1,3)==ok,"final fragment");
    check(w.frame(s1,5,WsKind::ping,true,a,1,3)==control,"control while completed");
    auto p=w.take(s1,1,3);
    check(p&&p->id==WsMessageId{s1,1}&&p->size==4&&p->bytes[0]==1&&p->bytes[3]==4,"complete body");
    check(!w.take(s1,1,3)&&!w.observe(1,3).message_deadline,"consume once");
    check(w.frame(s1,6,WsKind::binary,true,{},1,3)==ok,"empty body");
    p=w.take(s1,1,3);check(p&&p->size==0&&std::all_of(p->bytes.begin(),p->bytes.end(),[](auto x){return x==0;}),"empty clean body");
    check(w.frame(s1,7,WsKind::binary,true,a,1,4)==ok,"complete pending");
    check(w.frame(s1,8,WsKind::binary,true,b,1,4)==retired,"backpressure fail closed");
    empty_retired(w.observe(1,4));check(!w.take(s1,1,4),"pending revoked");
    check(w.cleanup_complete(s2,1,4)==ignored&&w.cleanup_complete(s1,1,4)==ok,"exact cleanup");
    check(w.cleanup_complete(s1,1,4)==ignored,"duplicate cleanup");
    check(ready(w,s2,4),"new generation");
    check(w.frame(s1,9,WsKind::binary,true,a,2,4)==ignored,"old frame");
    check(w.frame(s2,1,WsKind::binary,true,b,2,4)==ok,"new body");
    check(w.frame(s2,2,WsKind::close,true,{},2,4)==retired,"close revokes pending");
    empty_retired(w.observe(2,4));
    for(unsigned scenario=0;scenario<11;++scenario){
        MockWebSocket x(policy);check(ready(x,s1,0),"negative setup");
        std::array<std::uint8_t,ws_mock_control_capacity+1> big{};
        if(scenario==0)check(x.frame(s1,0,WsKind::binary,true,a,1,0)==retired,"zero identity");
        if(scenario==1)check(x.frame(s1,2,WsKind::binary,true,a,1,0)==retired,"sequence gap");
        if(scenario==2)check(x.frame(s1,1,WsKind::continuation,true,a,1,0)==retired,"orphan continuation");
        if(scenario==3)check(x.frame(s1,1,WsKind::text,true,a,1,0)==retired,"unsupported text");
        if(scenario==4)check(x.frame(s1,1,static_cast<WsKind>(255),true,a,1,0)==retired,"unknown kind");
        if(scenario==5)check(x.frame(s1,1,WsKind::ping,false,a,1,0)==retired,"fragmented control");
        if(scenario==6)check(x.frame(s1,1,WsKind::pong,true,big,1,0)==retired,"control overflow");
        if(scenario==7)check(x.frame(s1,1,WsKind::binary,true,big,1,0)==retired,"data overflow");
        if(scenario>=8){
            check(x.frame(s1,1,WsKind::binary,false,a,1,0)==ok,"partial setup");
            if(scenario==8)check(x.frame(s1,2,WsKind::binary,true,a,1,0)==retired,"nested message");
            if(scenario==9)check(x.frame(s1,1,WsKind::binary,false,a,1,0)==retired,"duplicate frame");
            if(scenario==10)check(x.frame(s1,2,WsKind::continuation,true,big,1,0)==retired,"continuation overflow");
        }
        empty_retired(x.observe(1,0));check(!x.take(s1,1,0),"no malformed exposure");
    }
    MockWebSocket timeout(policy);check(ready(timeout,s1,0)&&timeout.frame(s1,1,WsKind::binary,false,a,1,0)==ok,"timeout setup");
    check(timeout.frame(s1,2,WsKind::ping,true,{},1,4)==control,"late ping");
    check(timeout.frame(s1,3,WsKind::continuation,true,b,1,5)==retired,"inclusive message deadline");
    empty_retired(timeout.observe(1,5));
    MockWebSocket pending(policy);check(ready(pending,s1,0)&&pending.frame(s1,1,WsKind::binary,true,a,1,0)==ok,"pending timeout setup");
    check(!pending.take(s1,1,5),"unconsumed complete expires");
    empty_retired(pending.observe(1,5));
    MockWebSocket budget({20,5,3,1,42});check(ready(budget,s1,0),"frame budget setup");
    check(budget.frame(s1,1,WsKind::ping,true,{},1,0)==control&&budget.frame(s1,2,WsKind::ping,true,{},1,0)==retired,"finite control budget");
    MockWebSocket wrong(policy);check(wrong.begin(1,0)==ok&&wrong.step(s1,WsStep::connected,0,1,0)==ok,"peer setup");
    check(wrong.step(s1,WsStep::peer_verified,43,1,0)==retired,"wrong peer");
    MockWebSocket order(policy);check(order.begin(1,0)==ok&&order.step(s1,WsStep::ready,0,1,0)==retired,"no trust bypass");
    MockWebSocket clock(policy);check(ready(clock,s1,2),"clock setup");
    check(clock.cleanup_complete(s1,1,1)==ignored,"premature ack on regression");
    empty_retired(clock.observe(1,3));check(clock.cleanup_complete(s1,1,3)==ok&&clock.observe(1,3).phase==WsPhase::faulted,"fault cleanup");
    constexpr auto max=std::numeric_limits<Tick>::max();
    MockWebSocket overflow(policy);check(overflow.begin(1,max-1)==WsResult::unavailable&&!overflow.observe(1,max).cleanup_required,"overflow no owner");
    MockWebSocket clamp(policy);check(ready(clamp,s1,max-20),"clamp setup");
    check(clamp.frame(s1,1,WsKind::binary,false,a,1,max-2)==ok&&clamp.observe(1,max-2).message_deadline==max,"deadline clamp");
    check(clamp.frame(s1,2,WsKind::continuation,true,b,1,max)==retired,"max deadline expires");
    MockWebSocket one({20,5,1,64,42});check(ready(one,s1,0),"session budget setup");
    one.cancel();one.cancel();check(one.cleanup_complete(s1,1,0)==ok&&one.begin(1,0)==WsResult::unavailable,"finite sessions");
    for(auto bad:{WsPolicy{0,5,1,1,42},WsPolicy{1,0,1,1,42},WsPolicy{1,1,0,1,42},WsPolicy{1,1,1,0,42},WsPolicy{1,1,1,1,0}}){
        MockWebSocket x(bad);check(x.begin(1,0)==WsResult::unavailable&&x.observe(1,0).phase==WsPhase::faulted,"bad policy");
    }
    std::array<std::uint8_t,ws_mock_capacity> pattern{};
    for(std::size_t i=0;i<pattern.size();++i)pattern[i]=static_cast<std::uint8_t>(i+1);
    unsigned partitions{};
    for(std::size_t n=0;n<=pattern.size();++n){
        for(std::size_t split=0;split<=n;++split){
            MockWebSocket x(policy);check(ready(x,s1,0),"partition setup");
            std::span<std::uint8_t const> bytes(pattern);
            check(x.frame(s1,1,WsKind::binary,false,bytes.first(split),1,0)==ok,"partition prefix");
            check(!x.take(s1,1,0),"not exposed");
            check(x.frame(s1,2,WsKind::continuation,true,bytes.subspan(split,n-split),1,0)==ok,"partition suffix");
            auto body=x.take(s1,1,0);
            check(body&&body->size==n&&std::equal(body->bytes.begin(),body->bytes.begin()+static_cast<std::ptrdiff_t>(n),pattern.begin())&&
                std::all_of(body->bytes.begin()+static_cast<std::ptrdiff_t>(n),body->bytes.end(),[](auto q){return q==0;}),"partition content");
            ++partitions;
        }
    }
    check(partitions==561,"partition inventory");
    MockWifi wifi({10,2,3,3});MockWebSocket live(policy);
    check(wifi.start(0)==LinkResult::accepted&&wifi.event({1,1,LinkEventKind::associated},0)==LinkResult::accepted,"wifi associated");
    check(live.begin(wifi.view().link_token,0)==WsResult::unavailable,"association not link");
    check(wifi.event({1,2,LinkEventKind::ip_ready},0)==LinkResult::accepted,"wifi IP");
    auto token=[&](){return wifi.view().link_token;};
    check(live.begin(token(),0)==ok&&live.step(s1,WsStep::connected,0,token(),0)==ok&&live.step(s1,WsStep::peer_verified,42,token(),0)==ok&&live.step(s1,WsStep::ready,0,token(),0)==ok,"live ready");
    check(live.frame(s1,1,WsKind::binary,false,a,token(),0)==ok,"live partial");
    wifi.notify_loss();check(live.frame(s1,2,WsKind::continuation,true,b,token(),1)==retired,"loss before final");
    empty_retired(live.observe(token(),1));check(live.cleanup_complete(s1,token(),1)==ok,"live cleanup");
    MockWebSocket control_edge(policy);check(ready(control_edge,s1,0),"control bound setup");
    std::array<std::uint8_t,ws_mock_control_capacity> control_bytes{};
    check(control_edge.frame(s1,1,WsKind::binary,false,a,1,0)==ok,"partial before control");
    check(control_edge.frame(s1,2,WsKind::ping,true,control_bytes,1,0)==control,"exact control bound");
    check(control_edge.frame(s1,3,WsKind::continuation,true,b,1,0)==ok,"body survives control");
    auto historical=control_edge.take(s1,1,0);
    check(historical&&historical->size==4&&historical->bytes[0]==1&&historical->bytes[3]==4,"control leaves data intact");
    control_edge.cancel();check(control_edge.cleanup_complete(s1,1,0)==ok&&historical&&historical->size==4,"historical copy not live authority");
    MockWebSocket empty_frames({20,5,1,3,42});check(ready(empty_frames,s1,0),"empty frame budget setup");
    check(empty_frames.frame(s1,1,WsKind::binary,false,{},1,0)==ok,"empty opening");
    check(empty_frames.frame(s1,2,WsKind::continuation,false,{},1,0)==ok,"empty continuation");
    check(empty_frames.frame(s1,3,WsKind::continuation,false,{},1,0)==ok,"last allowed empty frame");
    check(empty_frames.frame(s1,4,WsKind::continuation,true,{},1,0)==retired,"empty fragments cannot bypass budget");
    empty_retired(empty_frames.observe(1,0));
    MockWebSocket rotated(policy);check(ready(rotated,s1,0),"rotation setup");
    check(rotated.frame(s1,1,WsKind::binary,true,a,1,0)==ok,"pending before rotation");
    check(!rotated.take(s1,2,1),"rotation revokes pending");
    empty_retired(rotated.observe(2,1));
    check(rotated.cleanup_complete(s1,2,1)==ok&&ready(rotated,s2,1),"new generation cleanup");
    check(rotated.frame(s1,2,WsKind::close,true,{},2,1)==ignored,"old close cannot retire new session");
    check(rotated.frame(s2,1,WsKind::binary,true,b,2,1)==ok,"new generation frame");
    auto fresh=rotated.take(s2,2,1);
    check(fresh&&fresh->id==WsMessageId{s2,1}&&fresh->bytes[0]==3,"new generation payload");
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    constexpr WsSessionId wide_id{wide,1};
    MockWebSocket compact(policy);
    check(ready(compact,wide_id,0),"wide link");
    check(compact.frame(s1,1,WsKind::binary,true,a,wide,0)==ignored,"narrow link not aliased");
    check(compact.frame(wide_id,1,WsKind::binary,false,a,wide,0)==ok,"wide scope partial");
    check(compact.frame(wide_id,2,WsKind::ping,true,{},wide,0)==control,"interleaved control");
    check(compact.frame(wide_id,3,WsKind::continuation,true,b,wide,0)==ok,"wide scope complete");
    auto compact_body=compact.take(wide_id,wide,0);
    check(compact_body&&compact_body->id==WsMessageId{wide_id,1}&&compact_body->size==4&&compact_body->bytes[3]==4,"reconstructed message identity");
    check(compact.frame(wide_id,4,WsKind::binary,true,{},wide,0)==ok,"empty subsequent message");
    compact_body=compact.take(wide_id,wide,0);
    check(compact_body&&compact_body->id==WsMessageId{wide_id,4}&&compact_body->size==0&&
          std::all_of(compact_body->bytes.begin(),compact_body->bytes.end(),[](auto q){return q==0;}),"clear body and reconstruct new frame");
    check(compact.frame(wide_id,wide+4,WsKind::binary,true,a,wide,0)==retired,"wide sequence not truncated");
    check(compact.cleanup_complete(s1,wide,0)==ignored&&compact.cleanup_complete(wide_id,wide,0)==ok,"full-width cleanup");
    MockWebSocket length(policy);check(ready(length,s1,0),"length setup");
    std::array<std::uint8_t,256> long_body{};
    check(length.frame(s1,1,WsKind::binary,true,long_body,1,0)==retired,"length not truncated");
    MockWebSocket returned(policy);check(ready(returned,s1,0),"return storage setup");
    check(returned.frame(s1,1,WsKind::binary,true,pattern,1,0)==ok,"full first body");
    auto saved=returned.take(s1,1,0);
    check(saved&&saved->bytes==pattern&&saved->id==WsMessageId{s1,1},"return owns full body");
    check(!returned.take(s1,1,0),"take exactly once");
    check(returned.frame(s1,2,WsKind::binary,true,{},1,0)==ok,"empty second body");
    auto empty=returned.take(s1,1,0);
    check(empty&&empty->size==0&&std::all_of(empty->bytes.begin(),empty->bytes.end(),[](auto q){return q==0;}),"no residual bytes");
    check(saved&&saved->bytes==pattern,"earlier copy independent");
    // Reuse storage after full nonzero data under each release path.
    // Inspect all public bytes, not just the declared message prefix.
    std::span<std::uint8_t const> full_pattern(pattern);
    for(std::size_t n=0;n<=pattern.size();++n){
        for(unsigned mode=0;mode<4;++mode){
            MockWebSocket x(policy);
            check(ready(x,s1,0),"reuse setup");
            check(x.frame(s1,1,WsKind::binary,mode!=1,full_pattern,1,0)==ok,"reuse full body");
            std::optional<WsMessage> old;
            if(mode==0){
                old=x.take(s1,1,0);
                check(old&&old->bytes==pattern&&old->id==WsMessageId{s1,1},"reuse consume");
                check(!x.take(s1,1,0),"reuse consumed once");
            }else{
                if(mode==3){
                    check(!x.take(s1,1,5),"reuse expired complete");
                }else{
                    x.cancel();
                    check(!x.take(s1,1,0),"reuse canceled body");
                }
                empty_retired(x.observe(1,5));
                check(x.cleanup_complete(s1,1,5)==ok&&ready(x,s2,5),"reuse cleanup and restart");
            }
            auto const session=mode==0?s1:s2;
            auto const seq=mode==0?2U:1U;
            auto const tick=mode==0?Tick{0}:Tick{5};
            auto const split=n/2;
            std::array<std::uint8_t,ws_mock_capacity> expected{};
            std::copy_n(pattern.begin(),n,expected.begin());
            check(x.frame(session,seq,WsKind::binary,false,full_pattern.first(split),session.link,tick)==ok,"reuse prefix");
            check(!x.take(session,session.link,tick),"reuse partial hidden");
            check(x.frame(session,seq+1U,WsKind::ping,true,full_pattern.first(1),session.link,tick)==control,"reuse control");
            check(x.frame(session,seq+2U,WsKind::continuation,true,full_pattern.subspan(split,n-split),session.link,tick)==ok,"reuse suffix");
            auto const body=x.take(session,session.link,tick);
            check(body&&body->id==WsMessageId{session,seq}&&body->size==n&&body->bytes==expected,"reuse exact full array");
            check(!x.take(session,session.link,tick),"reuse no stale exposure");
            if(mode==0)check(old&&old->bytes==pattern,"reuse historical copy independent");
        }
    }
    // Cross product of finite budget, accepted prefix and next raw identity.
    // Reference predicate is the pre-change full-width ordering rule.
    constexpr auto max_frame=std::numeric_limits<std::uint32_t>::max();
    constexpr std::array<std::uint32_t,4> frame_budgets{1,2,64,max_frame};
    unsigned sequence_cases{};
    for(auto limit:frame_budgets){
        for(std::uint32_t prefix=0;prefix<=std::min(limit,3U);++prefix){
            std::array<std::uint64_t,8> candidates{
                0,prefix,static_cast<std::uint64_t>(prefix)+1,
                static_cast<std::uint64_t>(prefix)+2,max_frame,
                std::uint64_t{1}<<32,(std::uint64_t{1}<<32)+prefix+1,
                std::numeric_limits<std::uint64_t>::max()};
            for(auto sequence:candidates){
                MockWebSocket x({20,5,1,limit,42});
                check(ready(x,s1,0),"sequence matrix ready");
                for(std::uint32_t i=1;i<=prefix;++i)
                    check(x.frame(s1,i,WsKind::ping,true,{},1,0)==control,"sequence matrix prefix");
                auto const accepted=sequence!=0&&sequence>prefix&&sequence-prefix==1&&sequence<=limit;
                check(x.frame(s1,sequence,WsKind::ping,true,{},1,0)==(accepted?control:retired),
                      "sequence matrix exact reference");
                auto const view=x.observe(1,0);
                check(view.frames_received==prefix+(accepted?1U:0U),"sequence matrix count");
                check(view.phase==(accepted?WsPhase::ready:WsPhase::retiring),"sequence matrix phase");
                if(!accepted)empty_retired(view);
                ++sequence_cases;
            }
        }
    }
    check(sequence_cases==104,"sequence matrix inventory");
    std::printf("THERMION_WEBSOCKET_MOCK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
