#include "sdk_resource_sample.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
namespace thm {
ResourceSample sample_internal_heap(std::uint64_t max_elapsed_us) noexcept {
    if(!max_elapsed_us)return {};
    auto const begin=esp_timer_get_time();
    if(begin<0)return {ResourceSampleStatus::invalid_clock};
    multi_heap_info_t info{};
    heap_caps_get_info(&info,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    auto const end=esp_timer_get_time();
    if(end<begin)return {ResourceSampleStatus::invalid_clock};
    auto const first=static_cast<std::uint64_t>(begin);
    auto const last=static_cast<std::uint64_t>(end);
    if(last-first>max_elapsed_us)return {ResourceSampleStatus::too_slow,first,last};
    if(info.largest_free_block>info.total_free_bytes||
       info.minimum_free_bytes>info.total_free_bytes)
        return {ResourceSampleStatus::inconsistent,first,last};
    return {ResourceSampleStatus::sampled,first,last,info.total_free_bytes,
        info.total_allocated_bytes,info.largest_free_block,info.minimum_free_bytes};
}
}
