#include "sdk_resource_correlation.hpp"
#include <cstdio>
#include <limits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool pass,char const* name){++checks;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
ResourceCapture fixture(std::uint64_t time,std::uint64_t seq){
    ResourceCapture c{};
    c.before={7,3,time,ResourcePhase::loaded,true};
    c.after={7,3,time+20,ResourcePhase::loaded,true};
    c.sequence=seq;
    c.heap.status=HeapPairStatus::sampled;c.heap.detail=ResourceSampleStatus::sampled;
    c.heap.internal={ResourceSampleStatus::sampled,time+1,time+4,100,200,80,50};
    // A sequential DMA free observation can exceed the earlier internal
    // value under concurrent frees; do not treat it as a simultaneous subset.
    c.heap.dma={ResourceSampleStatus::sampled,time+6,time+9,120,60,90,40};
    c.task.status=TaskSampleStatus::sampled;
    c.task.boot_tag=7;c.task.began_us=time+11;c.task.total_us=time+12;c.task.ended_us=time+14;
    c.task.count=2;c.task.tasks[0]={time/4,1};c.task.tasks[1]={time/2,2};
    return c;
}
}
int main(){
    using C=CaptureStatus;using I=ResourceIntervalStatus;using D=TaskDeltaStatus;
    ResourceCapturePolicy const p{20,120};
    for(unsigned mode=0;mode<30;++mode){
        auto c=fixture(100,1);auto policy=p;C expected=C::invalid;
        switch(mode){
        case 0:c.before.valid=false;break;
        case 1:c.after.valid=false;break;
        case 2:c.before.boot_tag=0;break;
        case 3:c.after.epoch=0;break;
        case 4:c.sequence=0;break;
        case 5:policy.max_capture_us=0;break;
        case 6:policy.max_interval_us=0;break;
        case 7:c.before.phase=static_cast<ResourcePhase>(255);break;
        case 8:c.heap.status=HeapPairStatus::dma_failed;break;
        case 9:c.heap.detail=ResourceSampleStatus::too_slow;break;
        case 10:c.heap.internal.status=ResourceSampleStatus::invalid_clock;break;
        case 11:c.heap.dma.largest_free_block=121;break;
        case 12:c.heap.internal.minimum_free_bytes=101;break;
        case 13:c.task.status=TaskSampleStatus::unavailable;break;
        case 14:c.task.count=17;break;
        case 15:c.task.tasks[1].id=1;break;
        case 16:c.after.epoch=4;expected=C::phase_changed;break;
        case 17:c.after.phase=ResourcePhase::stopped;expected=C::phase_changed;break;
        case 18:c.task.boot_tag=8;expected=C::phase_changed;break;
        case 19:c.before.observed_us=102;expected=C::clock_invalid;break;
        case 20:c.heap.internal.ended_us=107;expected=C::clock_invalid;break;
        case 21:c.heap.dma.ended_us=112;expected=C::clock_invalid;break;
        case 22:c.task.total_us=110;expected=C::clock_invalid;break;
        case 23:c.task.ended_us=121;expected=C::clock_invalid;break;
        case 24:c.after.observed_us=121;expected=C::too_slow;break;
        case 25:c.heap.internal.ended_us=100;expected=C::clock_invalid;break;
        case 26:c.heap.dma.ended_us=105;expected=C::clock_invalid;break;
        case 28:c.task.tasks[0].run_us=60;c.task.tasks[1].run_us=60;break;
        case 29:c.task.tasks[0].run_us=60;c.task.tasks[1].run_us=52;expected=C::valid;break;
        default:expected=C::valid;break;
        }
        check(validate_resource_capture(c,policy)==expected,"capture disposition");
    }
    for(unsigned mode=0;mode<18;++mode){
        auto a=fixture(100,1),b=fixture(200,2);auto policy=p;
        I expected=I::invalid;D detail=D::invalid;
        switch(mode){
        case 0:a.sequence=0;break;
        case 1:b.before.valid=false;break;
        case 2:b.before.epoch=b.after.epoch=4;expected=I::phase_changed;break;
        case 3:b.before.boot_tag=b.after.boot_tag=b.task.boot_tag=8;expected=I::phase_changed;break;
        case 4:b.before.phase=b.after.phase=ResourcePhase::started;expected=I::phase_changed;break;
        case 5:b.sequence=1;expected=I::discontinuity;break;
        case 6:b.sequence=3;expected=I::discontinuity;break;
        case 7:a.sequence=std::numeric_limits<std::uint64_t>::max();expected=I::discontinuity;break;
        case 8:b=fixture(119,2);expected=I::clock_invalid;break;
        case 9:policy.max_interval_us=119;expected=I::too_slow;break;
        case 10:b.task.count=1;expected=I::task_rejected;detail=D::roster_changed;break;
        case 11:b.task.tasks[0].id=3;expected=I::task_rejected;detail=D::roster_changed;break;
        case 12:b.task.tasks[0].run_us=24;expected=I::task_rejected;detail=D::counter_regressed;break;
        case 13:b.task.tasks[0].run_us=100;b.task.tasks[1].run_us=100;
            expected=I::task_rejected;detail=D::accounting_gap;break;
        case 14:std::swap(b.task.tasks[0],b.task.tasks[1]);expected=I::measured;detail=D::measured;break;
        case 15:a.sequence=std::numeric_limits<std::uint64_t>::max()-1;b.sequence=a.sequence+1;
            expected=I::measured;detail=D::measured;break;
        case 16:b=fixture(120,2);expected=I::measured;detail=D::measured;break;
        default:expected=I::measured;detail=D::measured;break;
        }
        ResourceInterval out{};out.task.count=16;out.task.tasks[0]={99,99};
        check(compare_resource_captures(a,b,policy,out)==expected&&out.status==expected,"interval disposition");
        check(out.task_status==detail,"task disposition");
        bool const good=expected==I::measured;
        auto const interval=b.task.total_us-a.task.total_us;
        auto const sum=mode==16?15U:75U;
        check(out.task.count==(good?2U:0U)&&out.task.interval_us==(good?interval:0U)&&
              out.task.accounted_us==(good?sum:0U)&&out.task.unattributed_us==(good?interval-sum:0U),"interval accounting");
        check(out.task.tasks[0].id==(good?(mode==14?2U:1U):0U)&&
              out.task.tasks[0].run_us==(good?(mode==14?50U:mode==16?5U:25U):0U),"identity and no stale rows");
    }
    // Entire timestamp chain at its maximum, with no addition in the validator.
    auto hi=fixture(std::numeric_limits<std::uint64_t>::max()-20,1);
    check(validate_resource_capture(hi,p)==C::valid,"maximum timestamp boundary");
    std::printf("THERMION_SDK_CORRELATION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
