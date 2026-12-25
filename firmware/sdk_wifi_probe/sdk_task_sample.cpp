#include "sdk_task_sample.hpp"
#include "sdkconfig.h"
#if defined(CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS) && CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS && \
    defined(CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64) && CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64 && \
    defined(CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER) && CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#define THM_TASK_STATS 1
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
TaskSampleStatus sample_task_counters(TaskSnapshot& out,
    std::uint64_t boot_tag,std::uint64_t max_elapsed_us) noexcept {
    out={};
#if defined(THM_TASK_STATS)
    static_assert(sizeof(configRUN_TIME_COUNTER_TYPE)==8);
    static_assert(configNUMBER_OF_CORES==1);
    static_assert(sizeof(UBaseType_t)<=sizeof(std::uint32_t));
    if(!boot_tag||!max_elapsed_us)return out.status=TaskSampleStatus::invalid_request;
    auto const begin=esp_timer_get_time();
    if(begin<0)return out.status=TaskSampleStatus::invalid_clock;
    // Fixed scratch capacity. SDK returns zero if it cannot fit all tasks.
    std::array<TaskStatus_t,task_sample_capacity> raw{};
    configRUN_TIME_COUNTER_TYPE total{};
    auto const count=uxTaskGetSystemState(raw.data(),static_cast<UBaseType_t>(raw.size()),&total);
    auto const end=esp_timer_get_time();
    if(end<begin)return out.status=TaskSampleStatus::invalid_clock;
    auto const first=static_cast<std::uint64_t>(begin),last=static_cast<std::uint64_t>(end);
    if(last-first>max_elapsed_us)return out.status=TaskSampleStatus::too_slow;
    if(!count||count>raw.size())return out.status=TaskSampleStatus::invalid_roster;
    out.count=count;out.total_us=total;
    for(std::size_t i=0;i<count;++i){
        if(raw[i].eCurrentState==eDeleted||raw[i].eCurrentState==eInvalid){
            out={};return out.status=TaskSampleStatus::invalid_roster;
        }
        out.tasks[i]={raw[i].ulRunTimeCounter,static_cast<std::uint32_t>(raw[i].xTaskNumber)};
    }
    if(!valid_roster(out)){out={};return out.status=TaskSampleStatus::invalid_roster;}
    out.boot_tag=boot_tag;out.began_us=first;out.ended_us=last;
    return out.status=TaskSampleStatus::sampled;
#else
    (void)boot_tag;(void)max_elapsed_us;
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
