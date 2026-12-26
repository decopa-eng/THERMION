#include "sdk_task_sampler.hpp"
#include <type_traits>
#include <cstdio>
#include <cstdlib>
#include <limits>
#ifdef THM_TEST_TASK_STATS
#include "freertos/task.h"
#include "esp_timer.h"
namespace {
unsigned calls{};
std::int64_t first{},last{};
UBaseType_t count{};
configRUN_TIME_COUNTER_TYPE total{};
TaskStatus_t rows[16]{};
}
extern "C" std::int64_t esp_timer_get_time(){
    if(calls==0){++calls;return first;}
    if(calls==2){++calls;return last;}
    std::abort();
}
extern "C" UBaseType_t uxTaskGetSystemState(TaskStatus_t* out,UBaseType_t capacity,configRUN_TIME_COUNTER_TYPE* t){
    if(calls!=1||!out||!t||capacity!=16)std::abort();
    for(UBaseType_t i=0;i<capacity;++i)if(out[i].xTaskNumber||out[i].ulRunTimeCounter)std::abort();
    ++calls;*t=total;
    for(UBaseType_t i=0;i<count&&i<capacity;++i)out[i]=rows[i];
    return count;
}
#endif
namespace {
unsigned checks{},failures{};
void check(bool pass,char const* name){++checks;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
}
int main(){
    using namespace thm;
    using S=TaskSampleStatus;using D=TaskDeltaStatus;
    static_assert(!std::is_copy_constructible_v<SdkTaskSampler>);
    static_assert(!std::is_move_constructible_v<SdkTaskSampler>);
    SdkTaskSampler sampler;
    TaskSnapshot sample{};
#ifdef THM_TEST_TASK_STATS
    for(unsigned mode=0;mode<18;++mode){
        calls=0;first=100;last=110;count=2;total=100;
        rows[0]={1,eReady,30};rows[1]={2,eBlocked,40};
        auto expected=S::sampled;
        std::uint64_t boot=7,budget=10;unsigned expected_calls=3;
        switch(mode){
        case 0:boot=0;expected=S::invalid_request;expected_calls=0;break;
        case 1:budget=0;expected=S::invalid_request;expected_calls=0;break;
        case 2:first=-1;expected=S::invalid_clock;expected_calls=1;break;
        case 3:last=99;expected=S::invalid_clock;break;
        case 4:last=111;expected=S::too_slow;break;
        case 5:count=0;expected=S::invalid_roster;break;
        case 6:count=17;expected=S::invalid_roster;break;
        case 7:rows[0].xTaskNumber=0;expected=S::invalid_roster;break;
        case 8:rows[1].xTaskNumber=1;expected=S::invalid_roster;break;
        case 9:rows[1].eCurrentState=eDeleted;expected=S::invalid_roster;break;
        case 10:rows[1].eCurrentState=eInvalid;expected=S::invalid_roster;break;
        case 11:rows[1].ulRunTimeCounter=101;expected=S::invalid_roster;break;
        case 12:total=99;expected=S::invalid_clock;break;
        case 13:total=111;expected=S::invalid_clock;break;
        case 14:total=110;break;
        case 16:rows[0].ulRunTimeCounter=60;rows[1].ulRunTimeCounter=60;expected=S::invalid_roster;break;
        case 17:rows[0].ulRunTimeCounter=60;rows[1].ulRunTimeCounter=40;break;
        default:break;
        }
        sample.count=16;sample.tasks[0]={99,99};
        check(sampler.sample(sample,boot,budget)==expected&&sample.status==expected,"sample status");
        check(calls==expected_calls,"exact SDK order");
        check(sample.count==(expected==S::sampled?2U:0U)&&sample.boot_tag==(expected==S::sampled?7U:0U),"rejected sample empty");
        check(sample.tasks[0].id==(expected==S::sampled?1U:0U),"no stale task row");
    }
#else
    sample.count=1;sample.tasks[0]={50,1};
    check(sampler.sample(sample,7,10)==S::unavailable&&sample.count==0&&sample.tasks[0].id==0,"disabled configuration inert");
#endif
    for(unsigned mode=0;mode<19;++mode){
        TaskSnapshot a{},b{};
        a.status=b.status=S::sampled;a.boot_tag=b.boot_tag=7;
        a.began_us=100;a.ended_us=110;b.began_us=200;b.ended_us=210;
        a.total_us=100;b.total_us=200;a.count=b.count=2;
        a.tasks[0]={20,1};a.tasks[1]={30,2};
        b.tasks[0]={70,2};b.tasks[1]={50,1};
        D expected=D::measured;
        switch(mode){
        case 0:b.status=S::too_slow;expected=D::invalid;break;
        case 1:b.boot_tag=8;expected=D::invalid;break;
        case 2:b.began_us=109;expected=D::invalid;break;
        case 3:b.ended_us=199;expected=D::invalid;break;
        // Keep the cumulative roster valid so these isolate total-clock regression.
        case 4:b.total_us=100;b.tasks[0].run_us=40;expected=D::counter_regressed;break;
        case 5:b.total_us=99;b.tasks[0].run_us=40;expected=D::counter_regressed;break;
        case 6:b.count=1;expected=D::roster_changed;break;
        case 7:b.tasks[1].id=3;expected=D::roster_changed;break;
        case 8:b.tasks[1].run_us=19;expected=D::counter_regressed;break;
        case 9:b.tasks[1].run_us=100;b.tasks[0].run_us=100;expected=D::accounting_gap;break;
        case 10:b.tasks[1].id=2;expected=D::invalid;break;
        case 11:b.count=17;expected=D::invalid;break;
        case 12:b.tasks[1].run_us=201;expected=D::invalid;break;
        case 13:a.boot_tag=b.boot_tag=0;expected=D::invalid;break;
        case 14:a.total_us=99;expected=D::invalid;break;
        case 15:b.total_us=211;expected=D::invalid;break;
        case 17:a.tasks[0].run_us=60;a.tasks[1].run_us=60;expected=D::invalid;break;
        case 18:b.tasks[0].run_us=150;b.tasks[1].run_us=100;expected=D::invalid;break;
        default:break;
        }
        TaskDelta delta{};delta.count=16;delta.tasks[0]={9,9};
        check(compare_task_counters(a,b,delta)==expected&&delta.status==expected,"delta disposition");
        bool const good=expected==D::measured;
        check(delta.count==(good?2U:0U)&&delta.interval_us==(good?100U:0U)&&
            delta.accounted_us==(good?70U:0U)&&delta.unattributed_us==(good?30U:0U),"delta totals");
        check(delta.tasks[0].id==(good?2U:0U)&&delta.tasks[0].run_us==(good?40U:0U),"reordered identity and no partial result");
    }
    {
        constexpr auto max=std::numeric_limits<std::uint64_t>::max();
        TaskSnapshot a{},b{};
        a.status=b.status=S::sampled;a.boot_tag=b.boot_tag=7;
        a.began_us=a.total_us=max-20;a.ended_us=max-19;
        b.began_us=b.total_us=max-10;b.ended_us=max-9;
        a.count=b.count=2;
        a.tasks[0]={max-25,1};a.tasks[1]={5,2};
        b.tasks[0]={max-15,1};b.tasks[1]={5,2};
        TaskDelta d{};
        check(compare_task_counters(a,b,d)==D::measured&&d.accounted_us==10,
              "exact cumulative budget at maximum");
        b.tasks[1].run_us=16;
        check(compare_task_counters(a,b,d)==D::invalid&&d.count==0&&d.tasks[0].id==0,
              "overflowing cumulative budget rejected");
    }
    std::printf("THERMION_SDK_TASK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
