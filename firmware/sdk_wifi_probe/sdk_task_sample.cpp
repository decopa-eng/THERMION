#include "sdk_task_sampler.hpp"
#if defined(THM_TASK_STATS)
#include "esp_timer.h"
#endif
namespace thm {
namespace {
bool valid_roster(TaskSnapshot const& s) noexcept {
    if(!s.count||s.count>s.tasks.size())return false;
    for(std::size_t i=0;i<s.count;++i){
        if(!s.tasks[i].id||s.tasks[i].run_us>s.total_us)return false;
        for(std::size_t j=0;j<i;++j)if(s.tasks[i].id==s.tasks[j].id)return false;
    }
    return true;
}
}
TaskSampleStatus SdkTaskSampler::sample(TaskSnapshot& out,
    std::uint64_t boot_tag,std::uint64_t max_elapsed_us) noexcept {
    return sample_impl(out,boot_tag,max_elapsed_us,false,0);
}
TaskSampleStatus SdkTaskSampler::sample_since(TaskSnapshot& out,std::uint64_t boot_tag,
    std::uint64_t anchor_us,std::uint64_t max_elapsed_us) noexcept {
    return sample_impl(out,boot_tag,max_elapsed_us,true,anchor_us);
}
TaskSampleStatus SdkTaskSampler::sample_impl(TaskSnapshot& out,
    std::uint64_t boot_tag,std::uint64_t max_elapsed_us,bool anchored,std::uint64_t anchor_us) noexcept {
    out={};
#if defined(THM_TASK_STATS)
    static_assert(sizeof(configRUN_TIME_COUNTER_TYPE)==8);
    static_assert(configNUMBER_OF_CORES==1);
    static_assert(sizeof(UBaseType_t)<=sizeof(std::uint32_t));
    if(!boot_tag||!max_elapsed_us)return out.status=TaskSampleStatus::invalid_request;
    auto const begin=esp_timer_get_time();
    if(begin<0)return out.status=TaskSampleStatus::invalid_clock;
    if(anchored){
        auto const start=static_cast<std::uint64_t>(begin);
        if(start<anchor_us)return out.status=TaskSampleStatus::invalid_clock;
        auto const spent=start-anchor_us;
        if(spent>=max_elapsed_us)return out.status=TaskSampleStatus::too_slow;
        max_elapsed_us-=spent;
    }
    // Clear typed scratch before and after SDK use. No task name/handle
    // is retained as a member value after return, even on rejected samples.
    raw_.fill(TaskStatus_t{});
    struct ClearOnReturn {
        std::array<TaskStatus_t,task_sample_capacity>& rows;
        ~ClearOnReturn(){rows.fill(TaskStatus_t{});}
    } clear{raw_};
    configRUN_TIME_COUNTER_TYPE total{};
    auto const count=uxTaskGetSystemState(raw_.data(),static_cast<UBaseType_t>(raw_.size()),&total);
    auto const end=esp_timer_get_time();
    if(end<begin)return out.status=TaskSampleStatus::invalid_clock;
    auto const first=static_cast<std::uint64_t>(begin),last=static_cast<std::uint64_t>(end);
    if(last-first>max_elapsed_us)return out.status=TaskSampleStatus::too_slow;
    if(!count||count>raw_.size())return out.status=TaskSampleStatus::invalid_roster;
    // The pinned RISC-V port returns the same ESP Timer clock here.
    if(total<first||total>last)return out.status=TaskSampleStatus::invalid_clock;
    out.count=count;out.total_us=total;
    for(std::size_t i=0;i<count;++i){
        if(raw_[i].eCurrentState==eDeleted||raw_[i].eCurrentState==eInvalid){
            out={};return out.status=TaskSampleStatus::invalid_roster;
        }
        out.tasks[i]={raw_[i].ulRunTimeCounter,static_cast<std::uint32_t>(raw_[i].xTaskNumber)};
    }
    if(!valid_roster(out)){out={};return out.status=TaskSampleStatus::invalid_roster;}
    out.boot_tag=boot_tag;out.began_us=first;out.ended_us=last;
    return out.status=TaskSampleStatus::sampled;
#else
    (void)boot_tag;(void)max_elapsed_us;(void)anchored;(void)anchor_us;
    return out.status;
#endif
}
TaskDeltaStatus compare_task_counters(TaskSnapshot const& before,
    TaskSnapshot const& after,TaskDelta& out) noexcept {
    out={};
    if(before.status!=TaskSampleStatus::sampled||after.status!=TaskSampleStatus::sampled||
       !before.boot_tag||before.boot_tag!=after.boot_tag||
       before.began_us>before.ended_us||after.began_us>after.ended_us||
       before.ended_us>after.began_us||!valid_roster(before)||!valid_roster(after))return out.status;
    if(after.total_us<=before.total_us)return out.status=TaskDeltaStatus::counter_regressed;
    if(before.total_us<before.began_us||before.total_us>before.ended_us||
       after.total_us<after.began_us||after.total_us>after.ended_us)return out.status;
    if(before.count!=after.count)return out.status=TaskDeltaStatus::roster_changed;
    auto const interval=after.total_us-before.total_us;
    std::uint64_t sum=0;
    // Validate all rows before publishing any result.
    for(std::size_t i=0;i<after.count;++i){
        auto const& a=after.tasks[i];
        std::size_t j=0;
        while(j<before.count&&before.tasks[j].id!=a.id)++j;
        if(j==before.count){out={};return out.status=TaskDeltaStatus::roster_changed;}
        if(a.run_us<before.tasks[j].run_us){out={};return out.status=TaskDeltaStatus::counter_regressed;}
        auto const delta=a.run_us-before.tasks[j].run_us;
        if(delta>interval-sum){out={};return out.status=TaskDeltaStatus::accounting_gap;}
        sum+=delta;out.tasks[i]={delta,a.id};
    }
    out.count=after.count;out.interval_us=interval;
    out.accounted_us=sum;out.unattributed_us=interval-sum;
    return out.status=TaskDeltaStatus::measured;
}
}
