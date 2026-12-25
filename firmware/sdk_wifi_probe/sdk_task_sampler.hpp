#pragma once
#include "sdk_task_sample.hpp"
#include "sdkconfig.h"
#if defined(CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS) && CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS && \
    defined(CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64) && CONFIG_FREERTOS_RUN_TIME_COUNTER_TYPE_U64 && \
    defined(CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER) && CONFIG_FREERTOS_RUN_TIME_STATS_USING_ESP_TIMER
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define THM_TASK_STATS 1
#endif
namespace thm {
// Single serialized diagnostic owner, outside the measured task stack.
// Explicit caller-owned storage, not global BSS or an implicit allocation.
// The owner must not be used concurrently, from an ISR or during critical
// operation. SDK enumeration may suspend scheduling and scan stacks.
// Boot identity and nonreuse of task IDs remain caller prerequisites.
class SdkTaskSampler final {
#if defined(THM_TASK_STATS)
    std::array<TaskStatus_t,task_sample_capacity> raw_{};
#endif
    [[nodiscard]] TaskSampleStatus sample_impl(TaskSnapshot&,std::uint64_t,std::uint64_t,bool,std::uint64_t) noexcept;
public:
    SdkTaskSampler() noexcept=default;
    SdkTaskSampler(SdkTaskSampler const&)=delete;
    SdkTaskSampler& operator=(SdkTaskSampler const&)=delete;
    [[nodiscard]] TaskSampleStatus sample(TaskSnapshot& out,
        std::uint64_t boot_tag,std::uint64_t max_elapsed_us) noexcept;
    [[nodiscard]] TaskSampleStatus sample_since(TaskSnapshot& out,std::uint64_t boot_tag,
        std::uint64_t anchor_us,std::uint64_t max_elapsed_us) noexcept;
};
}
