#include "sdk_resource_session.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include <cstdio>
#include <cstdlib>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool pass,char const* name){++checks;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
#if defined(THM_TASK_STATS)
struct Fixture {
    std::uint64_t base{100},sequence{};
    unsigned mode{},phase_calls{},clock_calls{},heap_calls{},task_calls{};
    ResourcePhase current{ResourcePhase::pre_init};
    bool phase_loss{};
    char trace[32]{};unsigned trace_len{};
    void log(char c){if(trace_len>=sizeof(trace)-1)std::abort();trace[trace_len++]=c;}
    void reset(unsigned m,std::uint64_t t){mode=m;base=t;phase_calls=clock_calls=heap_calls=task_calls=trace_len=0;for(auto& c:trace)c=0;}
    static bool reconcile(void* context,ResourcePhaseTracker& tracker) noexcept {
        auto& f=*static_cast<Fixture*>(context);f.log('P');
        auto const index=f.phase_calls++;
        if(f.phase_loss||(f.mode==1&&index==1)||(f.mode==3&&index==2))return false;
        if(f.mode==2&&index==1)f.current=ResourcePhase::prepared;
        if(f.mode==4&&index==0)++f.sequence;
        auto const now=f.base+10U*index;
        return tracker.observe(f.current,++f.sequence,now);
    }
};
Fixture* active{};
#endif
}
#if defined(THM_TASK_STATS)
extern "C" std::int64_t esp_timer_get_time(){
    auto& f=*active;f.log('C');
    unsigned const i=f.clock_calls++;
    constexpr std::int64_t offsets[]{0,1,3,4,6,10,11,14,20};
    if(i>=9)std::abort();
    if(f.mode==5&&i==0)return -1;
    if(f.mode==6&&i==1)return static_cast<std::int64_t>(f.base+20);
    if(f.mode==7&&i==6)return static_cast<std::int64_t>(f.base+20);
    if(f.mode==8&&i==1)return static_cast<std::int64_t>(f.base-1);
    if(f.mode==9&&i==6)return static_cast<std::int64_t>(f.base+9);
    if(f.mode==10&&i==7)return static_cast<std::int64_t>(f.base+21);
    if(f.mode==11&&i==4)return static_cast<std::int64_t>(f.base+21);
    if(f.mode==12&&i==8)return static_cast<std::int64_t>(f.base+19);
    if(f.mode==13&&i==1)return static_cast<std::int64_t>(f.base+15);
    if(f.mode==13&&i==2)return static_cast<std::int64_t>(f.base+20);
    if(f.mode==14&&i==6)return static_cast<std::int64_t>(f.base+19);
    if(f.mode==14&&i==7)return static_cast<std::int64_t>(f.base+20);
    if(f.mode==14&&i==8)return static_cast<std::int64_t>(f.base+20);
    return static_cast<std::int64_t>(f.base)+offsets[i];
}
extern "C" void heap_caps_get_info(multi_heap_info_t* out,std::uint32_t caps){
    auto& f=*active;f.log('H');
    unsigned const index=f.heap_calls++;
    if(!out||index>=2||caps!=(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT|(index?MALLOC_CAP_DMA:0U)))std::abort();
    *out=index?multi_heap_info_t{120,60,90,40,2,1,3}:multi_heap_info_t{100,200,80,50,3,2,5};
    if(f.mode==15&&index==0)out->largest_free_block=101;
}
extern "C" UBaseType_t uxTaskGetSystemState(TaskStatus_t* out,UBaseType_t capacity,configRUN_TIME_COUNTER_TYPE* total){
    auto& f=*active;f.log('T');++f.task_calls;
    if(!out||!total||capacity!=16)std::abort();
    for(UBaseType_t i=0;i<capacity;++i)if(out[i].xTaskNumber||out[i].ulRunTimeCounter)std::abort();
    *total=f.base+(f.mode==14?19U:12U);
    out[0]={1,eReady,f.base/4};out[1]={2,eBlocked,f.base/2};
    if(f.mode==16)out[1].xTaskNumber=1;
    return 2;
}
#endif
int main(){
    static_assert(!std::is_copy_constructible_v<SdkResourceCaptureSession>);
    static_assert(!std::is_move_constructible_v<SdkResourceCaptureSession>);
    using S=CaptureAttemptStatus;
    constexpr ResourceCapturePolicy policy{20,120};
    ResourceCapture out{};
#if defined(THM_TASK_STATS)
    for(unsigned mode=0;mode<17;++mode){
        Fixture f;active=&f;f.reset(mode,100);
        SdkResourceCaptureSession session(7,{&f,Fixture::reconcile});
        S expected=S::captured;unsigned ph=3,h=2,t=1,cl=9;
        switch(mode){
        case 1:expected=S::phase_invalid;ph=2;t=0;cl=5;break;
        case 2:expected=S::phase_changed;ph=2;t=0;cl=6;break;
        case 3:expected=S::phase_invalid;cl=8;break;
        case 4:expected=S::phase_invalid;ph=1;h=t=cl=0;break;
        case 5:expected=S::phase_invalid;ph=1;h=t=0;cl=1;break;
        case 6:case 8:expected=S::heap_failed;ph=1;h=t=0;cl=2;break;
        case 7:case 9:expected=S::task_failed;ph=2;t=0;cl=7;break;
        case 10:expected=S::task_failed;ph=2;cl=8;break;
        case 11:expected=S::heap_failed;ph=1;t=0;cl=5;break;
        case 12:expected=S::phase_invalid;break;
        case 13:expected=S::heap_failed;ph=1;h=1;t=0;cl=3;break;
        case 15:expected=S::heap_failed;ph=1;h=1;t=0;cl=3;break;
        case 16:expected=S::task_failed;ph=2;cl=8;break;
        default:break;
        }
        out.sequence=99;out.task.count=16;out.heap.internal.free_bytes=99;
        check(session.capture(out,policy)==expected,"bound capture disposition");
        check(f.phase_calls==ph&&f.heap_calls==h&&f.task_calls==t&&f.clock_calls==cl,"exact actual SDK stage calls");
        bool const good=expected==S::captured;
        check(out.sequence==(good?1U:0U)&&out.task.count==(good?2U:0U)&&
            out.heap.internal.free_bytes==(good?100U:0U)&&out.heap.dma.free_bytes==(good?120U:0U),"no stale or partial data");
        check(validate_resource_capture(out,policy)==(good?CaptureStatus::valid:CaptureStatus::invalid),"validated bound record");
        if(mode==0)check(out.before.observed_us==100&&out.task.total_us==112&&out.after.observed_us==120,"single actual clock domain");
        if(mode==1||mode==3||mode==4||mode==5||mode==12){
            f.reset(0,200);
            check(session.capture(out,policy)==S::phase_invalid&&f.trace_len==0,"terminal loss no more callbacks or SDK");
        }
    }
    Fixture f;active=&f;
    SdkResourceCaptureSession session(7,{&f,Fixture::reconcile});
    ResourceCapture a{},b{};ResourceInterval delta{};
    f.reset(0,100);check(session.capture(a,policy)==S::captured,"first actual adapter capture");
    f.reset(0,200);check(session.capture(b,policy)==S::captured&&b.sequence==2,"adjacent actual adapter capture");
    check(compare_resource_captures(a,b,policy,delta)==ResourceIntervalStatus::measured&&delta.task.accounted_us==75,"actual adapter interval");
    f.reset(7,300);check(session.capture(a,policy)==S::task_failed,"skipped task on exhausted budget");
    f.reset(0,400);check(session.capture(a,policy)==S::captured&&a.sequence==4,"failed attempt consumes sequence");
    check(compare_resource_captures(b,a,{20,400},delta)==ResourceIntervalStatus::discontinuity,"gap rejected");
    f.reset(0,500);SdkResourceCaptureSession missing(7,{});
    check(missing.capture(out,policy)==S::invalid_request&&f.trace_len==0&&!out.sequence,"missing source inert");
    SdkResourceCaptureSession bad_boot(0,{&f,Fixture::reconcile});
    check(bad_boot.capture(out,policy)==S::invalid_request&&f.trace_len==0,"invalid boot inert");
#else
    unsigned called=0;
    auto source=DiagnosticPhaseSource{&called,[](void* ctx,ResourcePhaseTracker&) noexcept {++*static_cast<unsigned*>(ctx);return true;}};
    SdkResourceCaptureSession disabled(7,source);
    out.sequence=99;
    check(disabled.capture(out,policy)==S::invalid_request&&!out.sequence&&called==0,"disabled profile no source or SDK invocation");
#endif
    std::printf("THERMION_SDK_SESSION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
