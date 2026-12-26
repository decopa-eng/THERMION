#include "sdk_resource_capture.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool pass,char const* msg){++checks;if(!pass){++failures;std::printf("FAIL %s\n",msg);}}
using P=ResourcePhase;
using S=CaptureAttemptStatus;
struct Fixture {
    std::uint64_t start{100};
    unsigned mode{},phase_calls{},heap_calls{},task_calls{};
    std::uint64_t heap_budget{},task_budget{},task_boot{};
    static ResourcePhaseStamp phase(void* ctx) noexcept {
        auto& f=*static_cast<Fixture*>(ctx);
        auto const index=f.phase_calls++;
        ResourcePhaseStamp s{7,3,f.start+10U*index,P::loaded,true};
        if(index==0&&f.mode==1)s.valid=false;
        if(index==0&&f.mode==2)s.boot_tag=8;
        if(index==0&&f.mode==3)s.phase=static_cast<P>(255);
        if(index==1&&f.mode==8)s.observed_us=f.start+5;
        if(index==1&&f.mode==9)s.epoch=4;
        if(index==1&&f.mode==10)s.valid=false;
        if(index==1&&f.mode==11)s.observed_us=f.start+20;
        if(index==2&&f.mode==16)s.observed_us=f.start+13;
        if(index==2&&f.mode==17)s.epoch=4;
        if(index==2&&f.mode==18)s.observed_us=f.start+21;
        if(index==2&&f.mode==19)s.valid=false;
        return s;
    }
    static HeapPairStatus heap(void* ctx,HeapPairSample& out,std::uint64_t budget) noexcept {
        auto& f=*static_cast<Fixture*>(ctx);++f.heap_calls;f.heap_budget=budget;
        auto const time=f.start;
        out.status=HeapPairStatus::sampled;out.detail=ResourceSampleStatus::sampled;
        out.internal={ResourceSampleStatus::sampled,time+1,time+3,100,200,80,50};
        out.dma={ResourceSampleStatus::sampled,time+4,time+6,120,60,90,40};
        if(f.mode==4)return HeapPairStatus::dma_failed;
        if(f.mode==5)out.detail=ResourceSampleStatus::too_slow;
        if(f.mode==6)out.dma.largest_free_block=121;
        if(f.mode==7)out.dma.began_us=time+2;
        return HeapPairStatus::sampled;
    }
    static TaskSampleStatus task(void* ctx,TaskSnapshot& out,std::uint64_t boot,std::uint64_t budget) noexcept {
        auto& f=*static_cast<Fixture*>(ctx);++f.task_calls;f.task_budget=budget;f.task_boot=boot;
        auto const time=f.start;
        out.status=TaskSampleStatus::sampled;out.boot_tag=boot;
        out.began_us=time+11;out.total_us=time+12;out.ended_us=time+14;
        out.count=2;out.tasks[0]={time/4,1};out.tasks[1]={time/2,2};
        if(f.mode==12)return TaskSampleStatus::unavailable;
        if(f.mode==13)out.status=TaskSampleStatus::invalid_roster;
        if(f.mode==14)out.began_us=time+9;
        if(f.mode==15)out.tasks[1].id=1;
        if(f.mode==20)out.boot_tag=8;
        if(f.mode==21){out.tasks[0].run_us=60;out.tasks[1].run_us=60;}
        return TaskSampleStatus::sampled;
    }
    ResourceCapturePort port() noexcept {return {this,phase,heap,task};}
};
}
int main(){
    static_assert(!std::is_copy_constructible_v<ResourcePhaseTracker>);
    static_assert(!std::is_move_constructible_v<ResourceCaptureCoordinator>);
    ResourcePhaseTracker q(7);
    check(!q.stamp(0).valid,"no stamp before first observation");
    check(q.observe(P::pre_init,1,0)&&q.stamp(0).epoch==1,"initial epoch");
    check(q.observe(P::pre_init,2,1)&&q.stamp(1).epoch==1,"repeat phase no epoch");
    for(unsigned i=1;i<=5;++i){
        auto phase=static_cast<P>(i);
        check(q.observe(phase,2U+i,1U+i),"ordered transition");
        auto const s=q.stamp(1U+i);
        check(s.valid&&s.phase==phase&&s.epoch==1U+i&&s.boot_tag==7,"exact epoch and boot");
    }
    check(q.observe(P::stopped,8,8)&&q.stamp(8).epoch==6,"stopped observation");
    check(!q.observe(P::pre_init,9,9)&&!q.stamp(9).valid,"no restart");
    check(q.stamp(9).epoch==7&&!q.observe(P::stopped,9,9),"terminal epoch");
    for(unsigned mode=0;mode<9;++mode){
        ResourcePhaseTracker r(mode==0?0U:7U);
        if(mode==0)check(!r.observe(P::pre_init,1,0),"zero boot rejected");
        else if(mode==1)check(!r.observe(P::prepared,1,0),"no skipped initial phase");
        else if(mode==2)check(!r.observe(P::pre_init,2,0),"no initial sequence gap");
        else{
            check(r.observe(P::pre_init,1,10),"setup tracker");
            switch(mode){
            case 3:check(!r.observe(P::prepared,1,11),"duplicate source rejected");break;
            case 4:check(!r.observe(P::prepared,3,11),"source gap rejected");break;
            case 5:check(!r.observe(P::loaded,2,11),"skipped phase rejected");break;
            case 6:check(!r.stamp(9).valid,"clock regression terminal");break;
            case 7:r.lose();break;
            default:check(!r.observe(static_cast<P>(255),2,11),"unknown phase rejected");break;
            }
        }
        auto const invalid=r.stamp(20);
        check(!invalid.valid&&!r.observe(P::pre_init,1,21),"no resurrection");
        r.lose();check(r.stamp(22).epoch==invalid.epoch,"loss replay no epoch reuse");
    }
    ResourcePhaseTracker abort(7);
    check(abort.observe(P::pre_init,1,0)&&abort.observe(P::stopped,2,1)&&abort.stamp(1).epoch==2,"explicit early stop");
    constexpr ResourceCapturePolicy policy{20,120};
    for(unsigned mode=0;mode<22;++mode){
        Fixture f;f.mode=mode;
        ResourceCaptureCoordinator owner(7);
        ResourceCapture out{};out.sequence=99;out.heap.internal.free_bytes=99;out.task.count=16;
        S expected=S::captured;
        unsigned ph=3,h=1,t=1;
        if(mode>=1&&mode<=3){expected=S::phase_invalid;ph=1;h=t=0;}
        if(mode>=4&&mode<=6){expected=S::heap_failed;ph=1;t=0;}
        if(mode==7){expected=S::clock_invalid;ph=1;t=0;}
        if(mode>=8&&mode<=11){
            ph=2;t=0;
            expected=mode==8?S::clock_invalid:mode==9?S::phase_changed:mode==10?S::phase_invalid:S::too_slow;
        }
        if(mode==12||mode==13){expected=S::task_failed;ph=2;}
        if(mode==14){expected=S::clock_invalid;ph=2;}
        if(mode==15||mode==21)expected=S::invalid_record;
        if(mode==16)expected=S::clock_invalid;
        if(mode==17||mode==20)expected=S::phase_changed;
        if(mode==18)expected=S::too_slow;
        if(mode==19)expected=S::phase_invalid;
        check(owner.capture(out,policy,f.port())==expected,"capture disposition");
        check(f.phase_calls==ph&&f.heap_calls==h&&f.task_calls==t,"exact staged callbacks");
        check(f.heap_budget==(h?20U:0U)&&f.task_budget==(t?10U:0U)&&f.task_boot==(t?7U:0U),"remaining budget and boot");
        bool const good=expected==S::captured;
        check(out.sequence==(good?1U:0U)&&out.heap.internal.free_bytes==(good?100U:0U)&&
              out.heap.dma.free_bytes==(good?120U:0U)&&out.task.count==(good?2U:0U),"no partial output");
        check(validate_resource_capture(out,policy)==(good?CaptureStatus::valid:CaptureStatus::invalid),"capture validity");
    }
    ResourceCaptureCoordinator owner(7);
    ResourceCapture a{},b{};ResourceInterval delta{};
    Fixture f;
    check(owner.capture(a,policy,f.port())==S::captured,"first capture");
    f=Fixture{};f.start=200;
    check(owner.capture(b,policy,f.port())==S::captured&&b.sequence==2,"adjacent capture");
    check(compare_resource_captures(a,b,policy,delta)==ResourceIntervalStatus::measured&&delta.task.accounted_us==75,"existing comparator composition");
    f=Fixture{};f.start=300;f.mode=4;
    check(owner.capture(a,policy,f.port())==S::heap_failed&&!a.sequence,"failed attempt");
    f=Fixture{};f.start=400;
    check(owner.capture(a,policy,f.port())==S::captured&&a.sequence==4,"failure consumes sequence");
    check(compare_resource_captures(b,a,{20,400},delta)==ResourceIntervalStatus::discontinuity,"gap cannot masquerade as adjacent");
    f=Fixture{};f.start=399;
    check(owner.capture(a,policy,f.port())==S::clock_invalid&&f.heap_calls==0,"cross-attempt monotonicity");
    check(owner.capture(a,policy,{})==S::invalid_request&&!a.sequence,"null port inert");
    f=Fixture{};f.start=500;
    check(owner.capture(a,policy,f.port())==S::captured&&a.sequence==7,"all failed attempts consumed");
    std::printf("THERMION_SDK_CAPTURE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
