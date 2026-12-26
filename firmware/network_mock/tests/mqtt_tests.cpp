#include "thm/mock_mqtt.hpp"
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
constexpr MqttPolicy policy{20,3,4,42};
constexpr auto ok=MqttResult::accepted,ignored=MqttResult::ignored,retired=MqttResult::retired;
constexpr MqttSessionId s1{1,1},s2{2,2};
constexpr MqttMessageId m1{s1,1},m2{s1,2},m3{s1,3};
constexpr std::array<std::uint8_t,2> a{1,2},b{3,4};
bool ready(MockMqtt& m,MqttSessionId id,Tick t){
    return m.begin(id.link,t)==ok&&m.step(id,MqttStep::connected,0,id.link,t)==ok&&
        m.step(id,MqttStep::peer_verified,42,id.link,t)==ok&&m.step(id,MqttStep::ready,0,id.link,t)==ok;
}
void empty_retired(MqttView v){
    check(v.phase==MqttPhase::retiring&&v.cleanup_required,"retired owner retained");
    check(!v.outbound_owned&&!v.outbound_inflight&&!v.transport_acknowledged&&!v.inbound_partial&&!v.inbound_complete&&!v.deadline,"payloads and readiness cleared");
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockMqtt>);
    MockMqtt m(policy);
    check(m.begin(std::nullopt,0)==MqttResult::unavailable,"no link");
    check(m.begin(1,0)==ok,"begin");
    check(m.enqueue(s1,a,1,0)==MqttResult::rejected,"connecting no queue");
    check(m.step(s1,MqttStep::connected,0,1,0)==ok,"connected");
    check(m.enqueue(s1,a,1,0)==MqttResult::rejected,"not trusted");
    check(m.step(s1,MqttStep::peer_verified,42,1,0)==ok,"synthetic trust");
    check(m.enqueue(s1,a,1,0)==MqttResult::rejected,"not app ready");
    check(m.step(s1,MqttStep::ready,0,1,0)==ok,"ready");
    check(m.enqueue(s1,a,1,1)==ok&&m.enqueue(s1,b,1,1)==ok,"fill queue");
    check(m.enqueue(s1,a,1,1)==MqttResult::full,"bounded queue");
    check(m.acknowledge(m1,1,1)==ignored,"ack before dispatch");
    auto p=m.dispatch(s1,1,1);
    check(p&&p->id==m1&&p->size==2&&p->bytes[0]==1&&p->bytes[1]==2,"first FIFO");
    check(!m.dispatch(s1,1,1),"single inflight");
    check(!m.take_delivery(s1,1,1),"no completion before ack");
    check(m.acknowledge(m2,1,1)==ignored,"future ack");
    check(m.acknowledge(m1,1,1)==ok&&m.acknowledge(m1,1,1)==ignored,"ack once");
    check(m.observe(1,1).transport_acknowledged&&m.observe(1,1).outbound_owned==2,"ack not resource consumption");
    check(m.take_delivery(s1,1,1)==m1&&!m.take_delivery(s1,1,1),"delivery consumed once");
    check(m.enqueue(s1,{},1,1)==ok,"ring wraps");
    p=m.dispatch(s1,1,1);check(p&&p->id==m2&&p->bytes[0]==3,"second FIFO");
    check(m.acknowledge(m1,1,1)==ignored,"retired ack");
    check(m.acknowledge(m2,1,1)==ok&&m.take_delivery(s1,1,1)==m2,"second delivery");
    p=m.dispatch(s1,1,1);check(p&&p->id==m3&&p->size==0&&std::all_of(p->bytes.begin(),p->bytes.end(),[](auto x){return x==0;}),"empty body cleared slot");
    check(m.acknowledge(m3,1,1)==ok&&m.take_delivery(s1,1,1)==m3,"third delivery");
    check(m.inbound_begin(m1,4,1,2)==ok,"inbound begin");
    check(m.inbound_append(m1,0,a,1,2)==ok,"prefix");
    check(!m.take_inbound(s1,1,2),"no partial exposure");
    check(m.inbound_begin(m2,1,1,2)==MqttResult::full,"only one inbound");
    check(m.inbound_append(m1,2,b,1,2)==ok,"suffix");
    check(!m.take_inbound(s1,1,2),"length not completion");
    check(m.inbound_complete(m1,1,2)==ok,"complete");
    p=m.take_inbound(s1,1,2);
    check(p&&p->id==m1&&p->size==4&&p->bytes[0]==1&&p->bytes[3]==4,"complete inbound body");
    check(!m.take_inbound(s1,1,2)&&m.inbound_begin(m1,4,1,2)==ignored,"consume and replay");
    check(m.inbound_append(m1,0,a,1,2)==ignored&&m.inbound_complete(m1,1,2)==ignored,"late inbound callbacks");
    check(m.inbound_begin(m2,0,1,2)==ok&&m.inbound_complete(m2,1,2)==ok,"zero length");
    p=m.take_inbound(s1,1,2);check(p&&p->size==0&&std::all_of(p->bytes.begin(),p->bytes.end(),[](auto x){return x==0;}),"zero body");
    check(m.enqueue(s1,a,1,2)==ok&&m.enqueue(s1,a,1,2)==MqttResult::rejected,"finite outbound budget");
    check(m.inbound_begin(m3,2,1,2)==ok,"partial before loss");
    empty_retired(m.observe(std::nullopt,3));
    check(m.begin(1,3)==MqttResult::unavailable,"old link cannot revive");
    check(m.begin(2,3)==MqttResult::rejected,"new link not cleanup");
    check(m.cleanup_complete(s2,2,3)==ignored&&m.cleanup_complete(s1,2,3)==ok,"exact cleanup");
    check(m.cleanup_complete(s1,2,3)==ignored&&ready(m,s2,3),"new session");
    check(m.acknowledge(m1,2,3)==ignored&&m.inbound_complete(m3,2,3)==ignored,"old session callbacks");
    check(m.enqueue(s2,b,2,3)==ok,"new session fresh queue");
    p=m.dispatch(s2,2,3);check(p&&p->id==MqttMessageId{s2,1},"composite ID");
    check(m.acknowledge(m1,2,3)==ignored,"same sequence old session");
    check(m.observe(2,23).phase==MqttPhase::retiring,"inclusive deadline");
    check(m.cleanup_complete(s2,2,23)==ok,"expired cleanup");
    MockMqtt wrong(policy);check(wrong.begin(1,0)==ok&&wrong.step(s1,MqttStep::connected,0,1,0)==ok,"wrong peer setup");
    check(wrong.step(s1,MqttStep::peer_verified,43,1,0)==retired,"wrong peer retires");
    MockMqtt order(policy);check(order.begin(1,0)==ok,"order setup");
    check(order.step(s1,MqttStep::ready,0,1,0)==retired,"cannot bypass trust");
    for(unsigned scenario=0;scenario<6;++scenario){
        MockMqtt x(policy);check(ready(x,s1,0),"negative setup");
        if(scenario==0)check(x.inbound_begin(m2,2,1,0)==retired,"sequence gap");
        else {
            check(x.inbound_begin(m1,2,1,0)==ok,"partial setup");
            if(scenario==1)check(x.inbound_append(m1,1,a,1,0)==retired,"wrong offset");
            if(scenario==2)check(x.inbound_append(m1,0,{},1,0)==retired,"empty fragment");
            if(scenario==3)check(x.inbound_complete(m1,1,0)==retired,"truncated");
            if(scenario==4){check(x.inbound_append(m1,0,a,1,0)==ok,"exact fill");check(x.inbound_append(m1,0,a,1,0)==retired,"duplicate fragment");}
            if(scenario==5)check(x.inbound_append(m2,0,a,1,0)==retired,"future fragment");
        }
        empty_retired(x.observe(1,0));check(!x.take_inbound(s1,1,0),"no corrupt body");
    }
    MockMqtt size(policy);check(ready(size,s1,0),"size setup");
    std::array<std::uint8_t,mqtt_mock_capacity+1> too_big{};
    check(size.enqueue(s1,too_big,1,0)==MqttResult::rejected,"oversize outbound");
    check(size.inbound_begin(m1,std::numeric_limits<std::size_t>::max(),1,0)==MqttResult::rejected,"oversize inbound");
    check(size.inbound_begin(m1,1,1,0)==ok&&size.inbound_append(m1,0,a,1,0)==retired,"fragment exceeds declared");
    MockMqtt clock(policy);check(ready(clock,s1,2),"clock setup");
    check(clock.cleanup_complete(s1,1,1)==ignored,"premature ack on clock regression");
    empty_retired(clock.observe(1,3));check(clock.cleanup_complete(s1,1,3)==ok&&clock.observe(1,3).phase==MqttPhase::faulted,"clock cleanup");
    MockMqtt overflow(policy);check(overflow.begin(1,std::numeric_limits<Tick>::max()-1)==MqttResult::unavailable&&!overflow.observe(1,std::numeric_limits<Tick>::max()).cleanup_required,"deadline overflow");
    MockMqtt cancel(policy);check(ready(cancel,s1,0)&&cancel.enqueue(s1,a,1,0)==ok,"cancel setup");
    cancel.cancel();cancel.cancel();empty_retired(cancel.observe(1,0));
    check(cancel.cleanup_complete(s1,1,0)==ok,"cancel cleanup");
    MockMqtt one({20,1,1,42});check(ready(one,s1,0),"one session");one.cancel();
    check(one.cleanup_complete(s1,1,0)==ok&&one.begin(1,0)==MqttResult::unavailable,"session budget");
    for(auto bad:{MqttPolicy{0,1,1,42},MqttPolicy{1,0,1,42},MqttPolicy{1,1,0,42},MqttPolicy{1,1,1,0}}){
        MockMqtt x(bad);check(x.begin(1,0)==MqttResult::unavailable&&x.observe(1,0).phase==MqttPhase::faulted,"invalid policy");
    }
    std::array<std::uint8_t,mqtt_mock_capacity> pattern{};
    for(std::size_t i=0;i<pattern.size();++i)pattern[i]=static_cast<std::uint8_t>(i+1);
    unsigned partitions{};
    for(std::size_t n=0;n<=pattern.size();++n){
        for(std::size_t split=0;split<=n;++split){
            MockMqtt x(policy);check(ready(x,s1,0)&&x.inbound_begin(m1,n,1,0)==ok,"partition setup");
            std::span<std::uint8_t const> bytes(pattern);
            if(split)check(x.inbound_append(m1,0,bytes.first(split),1,0)==ok,"prefix");
            if(split<n)check(x.inbound_append(m1,split,bytes.subspan(split,n-split),1,0)==ok,"suffix");
            check(!x.take_inbound(s1,1,0)&&x.inbound_complete(m1,1,0)==ok,"explicit completion");
            auto body=x.take_inbound(s1,1,0);
            check(body&&body->size==n&&std::equal(body->bytes.begin(),body->bytes.begin()+static_cast<std::ptrdiff_t>(n),pattern.begin())&&std::all_of(body->bytes.begin()+static_cast<std::ptrdiff_t>(n),body->bytes.end(),[](auto q){return q==0;}),"partition body and tail");
            ++partitions;
        }
    }
    check(partitions==561,"partition inventory");
    MockWifi wifi({10,2,3,3});MockMqtt live(policy);
    check(wifi.start(0)==LinkResult::accepted&&wifi.event({1,1,LinkEventKind::associated},0)==LinkResult::accepted,"live association");
    check(live.begin(wifi.view().link_token,0)==MqttResult::unavailable,"association not link");
    check(wifi.event({1,2,LinkEventKind::ip_ready},0)==LinkResult::accepted,"live IP");
    auto token=[&](){return wifi.view().link_token;};
    check(live.begin(token(),0)==ok&&live.step(s1,MqttStep::connected,0,token(),0)==ok&&live.step(s1,MqttStep::peer_verified,42,token(),0)==ok&&live.step(s1,MqttStep::ready,0,token(),0)==ok,"live ready");
    check(live.enqueue(s1,a,token(),0)==ok&&live.dispatch(s1,token(),0).has_value(),"live outbound");
    wifi.notify_loss();
    check(live.acknowledge(m1,token(),1)==retired,"loss before ack");empty_retired(live.observe(token(),1));
    check(live.cleanup_complete(s1,token(),1)==ok,"live cleanup");
    MockMqtt duplicate(policy);check(ready(duplicate,s1,0),"duplicate setup");
    check(duplicate.inbound_begin(m1,4,1,0)==ok&&duplicate.inbound_append(m1,0,a,1,0)==ok,"duplicate partial");
    check(duplicate.inbound_begin(m1,4,1,0)==ignored,"exact duplicate header");
    check(duplicate.inbound_append(m1,2,b,1,0)==ok&&duplicate.inbound_complete(m1,1,0)==ok,"duplicate did not reset offset");
    check(duplicate.inbound_begin(m1,3,1,0)==retired,"contradictory completed header");
    empty_retired(duplicate.observe(1,0));
    check(!duplicate.take_inbound(s1,1,0),"conflict revokes complete body");
    MockMqtt conflict(policy);check(ready(conflict,s1,0)&&conflict.inbound_begin(m1,4,1,0)==ok,"conflict setup");
    check(conflict.inbound_begin(m1,3,1,0)==retired,"contradictory partial header");
    empty_retired(conflict.observe(1,0));
    constexpr MqttMessageId zero{s1,0};
    for(unsigned mode=0;mode<3;++mode){
        MockMqtt x(policy);check(ready(x,s1,0),"zero sequence setup");
        if(mode==0)check(x.inbound_begin(zero,0,1,0)==retired,"zero header");
        if(mode==1)check(x.inbound_append(zero,0,a,1,0)==retired,"zero fragment");
        if(mode==2)check(x.inbound_complete(zero,1,0)==retired,"zero completion");
        empty_retired(x.observe(1,0));
    }
    MockMqtt full_body(policy);check(ready(full_body,s1,0),"full body setup");
    check(full_body.enqueue(s1,pattern,1,0)==ok&&full_body.enqueue(s1,a,1,0)==ok,"full body queue");
    auto historical=full_body.dispatch(s1,1,0);
    check(historical&&historical->size==pattern.size()&&historical->bytes==pattern,"exact capacity outbound");
    check(full_body.acknowledge(m1,1,0)==ok,"ack pending consumption");
    full_body.cancel();empty_retired(full_body.observe(1,0));
    check(!full_body.take_delivery(s1,1,0),"cancel revokes unconsumed delivery");
    check(full_body.cleanup_complete(s1,1,0)==ok&&historical&&historical->bytes==pattern,"historical copy not live authority");
    MockMqtt rotated(policy);check(ready(rotated,s1,0),"rotation setup");
    check(rotated.enqueue(s1,a,1,0)==ok&&rotated.dispatch(s1,1,0).has_value(),"rotation inflight");
    check(rotated.acknowledge(m1,2,1)==retired,"link changed before ack");
    empty_retired(rotated.observe(2,1));
    check(rotated.cleanup_complete(s1,2,1)==ok&&ready(rotated,s2,1),"rotate exact cleanup");
    check(rotated.enqueue(s2,b,2,1)==ok&&rotated.dispatch(s2,2,1).has_value(),"new inflight");
    check(rotated.acknowledge(m1,2,1)==ignored&&!rotated.take_delivery(s2,2,1),"old ack cannot satisfy new");
    check(rotated.acknowledge({s2,1},2,1)==ok&&rotated.take_delivery(s2,2,1)==MqttMessageId{s2,1},"new exact ack");
    // Private compact storage must never narrow untrusted external IDs before
    // comparison; IDs with identical low 32 bits remain distinct.
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    MockMqtt compact({20,3,std::numeric_limits<std::uint32_t>::max(),42});
    check(ready(compact,s1,0)&&compact.enqueue(s1,a,1,0)==ok,"compact queue setup");
    auto sent=compact.dispatch(s1,1,0);
    check(sent&&sent->id==m1&&sent->size==a.size(),"full identity reconstructed");
    check(compact.acknowledge({s1,wide},1,0)==ignored,"wide ack not aliased");
    check(compact.acknowledge(m1,1,0)==ok&&compact.take_delivery(s1,1,0)==m1,"exact ack unchanged");
    check(compact.inbound_begin({s1,wide},2,1,0)==MqttResult::rejected,"wide inbound header not truncated");
    check(compact.inbound_begin(m1,2,1,0)==ok&&compact.inbound_append(m1,0,a,1,0)==ok&&
          compact.inbound_complete(m1,1,0)==ok,"compact inbound");
    auto received=compact.take_inbound(s1,1,0);
    check(received&&received->id==m1&&received->size==2&&received->bytes[0]==1,"full inbound identity");
    compact.cancel();
    check(compact.cleanup_complete(s1,1,0)==ok&&ready(compact,s2,0),"compact generation reset");
    constexpr MqttMessageId new_first{s2,1};
    check(compact.inbound_begin(new_first,0,2,0)==ok&&compact.inbound_complete(new_first,2,0)==ok,"new generation same sequence");
    received=compact.take_inbound(s2,2,0);
    check(received&&received->id==new_first&&received->size==0&&
          std::all_of(received->bytes.begin(),received->bytes.end(),[](auto q){return q==0;}),"fresh session and cleared body");
    MockMqtt wide_fragment(policy);
    check(ready(wide_fragment,s1,0)&&wide_fragment.inbound_begin(m1,2,1,0)==ok,"wide fragment setup");
    check(wide_fragment.inbound_append({s1,wide},0,a,1,0)==retired,"wide fragment not aliased");
    empty_retired(wide_fragment.observe(1,0));
    MockMqtt returned(policy);check(ready(returned,s1,0),"return storage setup");
    check(returned.enqueue(s1,pattern,1,0)==ok,"full outgoing");
    auto sent_copy=returned.dispatch(s1,1,0);
    check(sent_copy&&sent_copy->id==m1&&sent_copy->bytes==pattern,"outgoing copy");
    check(returned.acknowledge(m1,1,0)==ok&&returned.take_delivery(s1,1,0)==m1,"release outgoing");
    check(returned.inbound_begin(m1,pattern.size(),1,0)==ok&&returned.inbound_append(m1,0,pattern,1,0)==ok&&returned.inbound_complete(m1,1,0)==ok,"full incoming");
    auto received_copy=returned.take_inbound(s1,1,0);
    check(received_copy&&received_copy->id==m1&&received_copy->bytes==pattern,"incoming copy");
    check(!returned.take_inbound(s1,1,0),"incoming consumed once");
    check(returned.inbound_begin(m2,0,1,0)==ok&&returned.inbound_complete(m2,1,0)==ok,"empty incoming");
    auto empty_copy=returned.take_inbound(s1,1,0);
    check(empty_copy&&empty_copy->size==0&&std::all_of(empty_copy->bytes.begin(),empty_copy->bytes.end(),[](auto q){return q==0;}),"clear incoming tail");
    check(sent_copy&&received_copy&&sent_copy->bytes==pattern&&received_copy->bytes==pattern,"copies survive storage reuse");
    // Reuse both outbound slots and inbound storage after a full nonzero
    // payload. Check the entire public array, including bytes past size.
    std::span<std::uint8_t const> full_pattern(pattern);
    for(std::size_t n=0;n<=pattern.size();++n){
        for(bool reset:{false,true}){
            MockMqtt x(policy);
            check(ready(x,s1,0),"reuse setup");
            check(x.enqueue(s1,full_pattern,1,0)==ok&&x.enqueue(s1,full_pattern,1,0)==ok,"reuse fill both");
            check(x.inbound_begin(m1,pattern.size(),1,0)==ok&&
                  x.inbound_append(m1,0,full_pattern,1,0)==ok&&x.inbound_complete(m1,1,0)==ok,"reuse full inbound");
            if(reset){
                x.cancel();
                check(x.cleanup_complete(s1,1,0)==ok&&ready(x,s2,0),"reuse retire and restart");
            }else{
                for(auto id:{m1,m2}){
                    auto const old=x.dispatch(s1,1,0);
                    check(old&&old->id==id&&old->bytes==pattern,"reuse original outgoing");
                    check(x.acknowledge(id,1,0)==ok&&x.take_delivery(s1,1,0)==id,"reuse release outgoing");
                }
                auto const old=x.take_inbound(s1,1,0);
                check(old&&old->bytes==pattern,"reuse release inbound");
            }
            auto const session=reset?s2:s1;
            auto const link=session.link;
            auto const first=reset?1U:3U;
            auto const inbound=reset?1U:2U;
            std::array<std::uint8_t,mqtt_mock_capacity> expected{};
            std::copy_n(pattern.begin(),n,expected.begin());
            auto const short_body=full_pattern.first(n);
            check(x.enqueue(session,short_body,link,0)==ok&&
                  x.enqueue(session,short_body,link,0)==ok,"reuse enqueue both slots");
            for(auto seq:{first,first+1U}){
                MqttMessageId const id{session,seq};
                auto const body=x.dispatch(session,link,0);
                check(body&&body->id==id&&body->size==n&&body->bytes==expected,"reuse outbound entire array");
                check(x.acknowledge(id,link,0)==ok&&x.take_delivery(session,link,0)==id,"reuse exact ack");
            }
            MqttMessageId const id{session,inbound};
            check(x.inbound_begin(id,n,link,0)==ok,"reuse inbound begin");
            if(n)check(x.inbound_append(id,0,short_body,link,0)==ok,"reuse inbound append");
            check(x.inbound_complete(id,link,0)==ok,"reuse inbound complete");
            auto const body=x.take_inbound(session,link,0);
            check(body&&body->id==id&&body->size==n&&body->bytes==expected,"reuse inbound entire array");
            check(!x.take_inbound(session,link,0)&&!x.dispatch(session,link,0),"reuse no stale data");
        }
    }
    // Full-width identity invalidation, renewal and cleanup.
    constexpr std::uint64_t link_ids[]{1,0xffffffffULL,0x100000000ULL,
        std::numeric_limits<std::uint64_t>::max()-1};
    for(auto first:link_ids){
        auto const next=first+1;
        MqttSessionId const id{first,1}, newer{next,1}, restarted{next,2};
        MockMqtt idle(policy);
        check(idle.observe(first,0).phase==MqttPhase::idle,"link high water without owner");
        check(idle.begin(std::nullopt,0)==MqttResult::unavailable,"idle link lost");
        check(idle.begin(first,0)==MqttResult::unavailable,"idle lost link never revives");
        check(ready(idle,newer,0),"idle higher link accepted");
        idle.cancel();
        check(idle.cleanup_complete(newer,next,0)==ok&&ready(idle,restarted,0),
              "cancel and exact cleanup preserve valid link");
        MockMqtt owned(policy);
        check(ready(owned,id,0)&&owned.enqueue(id,a,first,0)==ok,"owned high water setup");
        check(owned.observe(0,0).phase==MqttPhase::retiring,"zero token retires owner");
        check(owned.cleanup_complete(id,first,0)==ok,"cleanup despite invalid link");
        check(owned.begin(first,0)==MqttResult::unavailable,"retired token cannot revive");
        check(ready(owned,restarted,0),"higher token and session accepted");
        check(owned.acknowledge({id,1},next,0)==ignored,"old composite identity ignored");
        check(owned.observe(first,0).phase==MqttPhase::retiring,"lower token revokes current");
        check(owned.cleanup_complete(restarted,next,0)==ok,"cleanup after lower token");
        check(owned.begin(next,0)==MqttResult::unavailable,"revoked high water cannot revive");
    }
    MockMqtt final_link(policy);
    constexpr auto max_link=std::numeric_limits<std::uint64_t>::max();
    check(ready(final_link,{max_link,1},1),"maximum link accepted");
    check(final_link.observe(max_link,0).phase==MqttPhase::retiring,"clock regression retires max link");
    check(final_link.cleanup_complete({max_link,1},max_link,1)==ok,"terminal cleanup exact");
    check(final_link.begin(max_link,1)==MqttResult::unavailable,"terminal link cannot revive");
    std::printf("THERMION_MQTT_MOCK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
