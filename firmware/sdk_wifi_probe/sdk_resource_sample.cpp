#include "sdk_resource_sample.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
namespace thm {
namespace {
ResourceSample sample_heap(std::uint32_t caps,std::uint64_t max_elapsed_us) noexcept {
    if(!max_elapsed_us)return {};
    auto const begin=esp_timer_get_time();
    if(begin<0)return {ResourceSampleStatus::invalid_clock};
    multi_heap_info_t info{};
    heap_caps_get_info(&info,caps);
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
ResourceSample sample_internal_heap(std::uint64_t max_elapsed_us) noexcept {
    return sample_heap(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT,max_elapsed_us);
}
ResourceSample sample_internal_dma_heap(std::uint64_t max_elapsed_us) noexcept {
    return sample_heap(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT,max_elapsed_us);
}
HeapPairStatus sample_internal_heap_pair(HeapPairSample& out,std::uint64_t max_elapsed_us) noexcept {
    out={};
    if(!max_elapsed_us)return out.status;
    auto const internal=sample_internal_heap(max_elapsed_us);
    if(internal.status!=ResourceSampleStatus::sampled){
        out.detail=internal.status;return out.status=HeapPairStatus::internal_failed;
    }
    auto const consumed=internal.ended_us-internal.began_us;
    // Do not start another SDK query if the first consumed the budget.
    if(consumed>=max_elapsed_us){
        out.detail=ResourceSampleStatus::too_slow;return out.status=HeapPairStatus::too_slow;
    }
    auto const dma=sample_internal_dma_heap(max_elapsed_us-consumed);
    if(dma.status!=ResourceSampleStatus::sampled){
        out.detail=dma.status;return out.status=HeapPairStatus::dma_failed;
    }
    if(dma.began_us<internal.ended_us){
        out.detail=ResourceSampleStatus::invalid_clock;return out.status=HeapPairStatus::invalid_clock;
    }
    if(dma.ended_us-internal.began_us>max_elapsed_us){
        out.detail=ResourceSampleStatus::too_slow;return out.status=HeapPairStatus::too_slow;
    }
    out.internal=internal;out.dma=dma;out.detail=ResourceSampleStatus::sampled;
    return out.status=HeapPairStatus::sampled;
}
}
