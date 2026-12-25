#include "thm/mock_wifi.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool v,char const* s) {++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr LinkPolicy policy{10,2,3,3};
constexpr auto ok=LinkResult::accepted, retired=LinkResult::retired, ignored=LinkResult::ignored;
constexpr auto assoc=LinkEventKind::associated, ip=LinkEventKind::ip_ready;
bool ready(MockWifi& w,Tick t,std::uint64_t a) {
    return w.event({a,1,assoc},t)==ok&&w.event({a,2,ip},t)==ok;
}
void unavailable(MockWifi const& w) {
    auto v=w.view();check(!v.ip&&!v.link_token,"no link token");check(!v.association,"no association");
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockWifi>);
    MockWifi w(policy);
    unavailable(w);
    check(w.start(0)==ok,"start");
    check(w.view().cleanup_required&&w.view().deadline==10,"owned bounded attempt");
    check(w.start(0)==LinkResult::rejected,"no duplicate start");
    check(w.event({1,1,assoc},1)==ok,"association");
    check(w.view().association&&!w.view().ip&&!w.view().link_token,"association not IP");
    check(w.event({1,2,ip},2)==ok,"IP");
    check(w.view().link_token==1&&!w.view().deadline,"link token only");
    check(w.event({1,2,ip},2)==ignored,"duplicate not renewal");
    check(w.event({1,3,LinkEventKind::ip_changed},3)==retired,"IP change retires");
    unavailable(w);
    check(w.view().cleanup_required&&w.view().phase==LinkPhase::retiring,"wait for cleanup");
    check(w.poll(100)==ignored,"no retry before cleanup");
    check(w.cleanup_complete(2,100)==ignored,"wrong cleanup identity");
    check(w.event({1,4,assoc},100)==ignored,"retired callback");
    check(w.cleanup_complete(1,100)==ok,"exact cleanup");
    check(w.view().phase==LinkPhase::backoff&&w.view().deadline==102&&!w.view().cleanup_required,"bounded retry");
    check(w.cleanup_complete(1,101)==ignored,"duplicate cleanup");
    check(w.poll(101)==ignored,"not early");
    check(w.poll(102)==ok&&w.view().attempt==2,"new attempt");
    check(w.event({1,5,ip},102)==ignored,"old callback cannot affect new attempt");
    check(ready(w,103,2)&&w.view().link_token==2,"new token");
    w.notify_loss();unavailable(w);
    check(w.cleanup_complete(2,104)==ok&&w.view().deadline==107,"capped exponential delay");
    check(w.poll(107)==ok,"third attempt");
    check(w.poll(117)==retired,"inclusive deadline");
    check(w.cleanup_complete(3,117)==ok&&w.view().phase==LinkPhase::stopped,"retry budget exhausted");
    check(w.poll(200)==ignored&&w.start(200)==LinkResult::rejected,"no automatic restart");
    MockWifi conflict(policy);check(conflict.start(0)==ok&&ready(conflict,1,1),"duplicate conflict setup");
    check(conflict.event({1,2,LinkEventKind::disconnected},1)==retired,"same sequence different event retires");
    unavailable(conflict);
    check(conflict.view().cleanup_required,"conflict retains ownership");
    MockWifi gap(policy);check(gap.start(0)==ok,"gap start");
    check(gap.event({1,2,assoc},0)==retired,"gap retires");unavailable(gap);
    MockWifi zero(policy);check(zero.start(0)==ok,"zero start");
    check(zero.event({1,0,assoc},0)==retired,"zero sequence rejected");
    MockWifi ordering(policy);check(ordering.start(0)==ok,"order start");
    check(ordering.event({1,1,ip},0)==retired,"IP before association");
    MockWifi malformed(policy);check(malformed.start(0)==ok,"malformed start");
    check(malformed.event({1,1,static_cast<LinkEventKind>(255)},0)==retired,"unknown kind");
    MockWifi late(policy);check(late.start(0)==ok,"late start");
    check(late.event({1,1,assoc},10)==retired,"event cannot bypass timeout");
    MockWifi stop(policy);check(stop.start(0)==ok&&ready(stop,1,1),"stop setup");
    stop.stop();stop.stop();unavailable(stop);
    check(stop.cleanup_complete(1,2)==ok&&stop.view().phase==LinkPhase::stopped,"stop no retry");
    MockWifi clock(policy);check(clock.start(10)==ok&&ready(clock,11,1),"clock setup");
    check(clock.poll(9)==LinkResult::unavailable,"clock regression");unavailable(clock);
    check(clock.cleanup_complete(1,12)==ok&&clock.view().phase==LinkPhase::faulted,"cleanup despite bad clock");
    check(clock.poll(13)==LinkResult::unavailable,"clock fault latched");
    MockWifi premature(policy);
    check(premature.start(10)==ok&&ready(premature,11,1),"premature cleanup setup");
    check(premature.cleanup_complete(1,9)==ignored,"premature ack cannot release on clock fault");
    check(premature.view().cleanup_required&&premature.view().phase==LinkPhase::retiring,"clock fault retires before ack");
    check(premature.cleanup_complete(1,12)==ok&&premature.view().phase==LinkPhase::faulted,"subsequent matching ack releases");
    constexpr auto max=std::numeric_limits<Tick>::max();
    MockWifi overflow(policy);check(overflow.start(max-9)==LinkResult::unavailable,"deadline overflow");
    check(overflow.view().phase==LinkPhase::faulted&&!overflow.view().cleanup_required,"no phantom ownership");
    MockWifi retry_overflow(policy);check(retry_overflow.start(max-10)==ok,"max deadline");
    check(retry_overflow.poll(max)==retired,"max expires");
    check(retry_overflow.cleanup_complete(1,max)==ok&&retry_overflow.view().phase==LinkPhase::faulted,"retry overflow");
    constexpr LinkPolicy invalid[]={{0,2,3,3},{10,0,3,3},{10,4,3,3},{10,2,3,0}};
    for(auto p:invalid){MockWifi x(p);check(x.view().phase==LinkPhase::faulted&&x.start(0)!=ok,"invalid policy");unavailable(x);}
    MockWifi stopped(policy);stopped.stop();check(stopped.start(0)!=ok,"stop before start");
    MockWifi backoff(policy);check(backoff.start(0)==ok,"backoff setup");
    backoff.notify_loss();check(backoff.cleanup_complete(1,0)==ok,"backoff cleanup");
    backoff.stop();check(backoff.poll(2)==ignored&&backoff.view().phase==LinkPhase::stopped,"stop cancels retry");
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    MockWifi compact(policy);
    check(compact.start(0)==ok&&compact.view().attempt==1,"compact attempt");
    check(compact.event({wide,1,assoc},0)==ignored,"wide attempt not aliased");
    check(compact.event({1,1,assoc},0)==ok&&compact.event({1,1,assoc},0)==ignored,"exact association replay");
    check(compact.event({1,2,ip},0)==ok&&compact.event({1,2,ip},0)==ignored,"exact IP replay");
    check(compact.event({1,wide,ip},0)==retired,"wide sequence not aliased");
    check(compact.cleanup_complete(wide,0)==ignored&&compact.cleanup_complete(1,0)==ok,"full-width cleanup");
    check(compact.poll(2)==ok&&compact.view().attempt==2&&compact.view().attempts_started==2,"count and attempt remain equal");
    check(compact.event({1,1,assoc},2)==ignored&&compact.event({2,1,assoc},2)==ok,"old attempt ignored");
    check(compact.event({2,1,ip},2)==retired,"conflicting association replay");
    std::printf("THERMION_NETWORK_MOCK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
