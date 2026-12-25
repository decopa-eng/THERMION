#include "sdk_resource_sample.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
namespace thm {
namespace {
ResourceSample sample_heap_at(std::uint32_t caps,std::uint64_t max_elapsed_us,
                              std::int64_t begin) noexcept {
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
ResourceSample sample_heap(std::uint32_t caps,std::uint64_t max_elapsed_us) noexcept {
    if(!max_elapsed_us)return {};
    return sample_heap_at(caps,max_elapsed_us,esp_timer_get_time());
}
}
ResourceSample sample_internal_heap(std::uint64_t max_elapsed_us) noexcept {
    return sample_heap(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT,max_elapsed_us);
}
ResourceSample sample_internal_dma_heap(std::uint64_t max_elapsed_us) noexcept {
    return sample_heap(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT,max_elapsed_us);
}
namespace {
HeapPairStatus pair_at(HeapPairSample& out,std::uint64_t max_elapsed_us,std::int64_t first) noexcept {
    auto const internal=sample_heap_at(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT,max_elapsed_us,first);
    if(internal.status!=ResourceSampleStatus::sampled){
        out.detail=internal.status;return out.status=HeapPairStatus::internal_failed;
    }
    auto const consumed=internal.ended_us-internal.began_us;
    // Do not start another SDK query if the first consumed the budget.
    if(consumed>=max_elapsed_us){
        out.detail=ResourceSampleStatus::too_slow;return out.status=HeapPairStatus::too_slow;
    }
    auto const start=esp_timer_get_time();
    if(start<0){
        out.detail=ResourceSampleStatus::invalid_clock;return out.status=HeapPairStatus::dma_failed;
    }
    auto const second=static_cast<std::uint64_t>(start);
    if(second<internal.ended_us){
        out.detail=ResourceSampleStatus::invalid_clock;return out.status=HeapPairStatus::invalid_clock;
    }
    auto const spent=second-internal.began_us;
    // A preemption or scheduling gap counts against the shared budget.
    // Do not begin heap traversal when the deadline has already arrived.
    if(spent>=max_elapsed_us){
        out.detail=ResourceSampleStatus::too_slow;return out.status=HeapPairStatus::too_slow;
    }
    auto const dma=sample_heap_at(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT,
                                  max_elapsed_us-spent,start);
    if(dma.status!=ResourceSampleStatus::sampled){
        out.detail=dma.status;
        return out.status=dma.status==ResourceSampleStatus::too_slow?
            HeapPairStatus::too_slow:HeapPairStatus::dma_failed;
    }
    out.internal=internal;out.dma=dma;out.detail=ResourceSampleStatus::sampled;
    return out.status=HeapPairStatus::sampled;
}
} // namespace
HeapPairStatus sample_internal_heap_pair(HeapPairSample& out,std::uint64_t max_elapsed_us) noexcept {
    out={};
    if(!max_elapsed_us)return out.status;
    return pair_at(out,max_elapsed_us,esp_timer_get_time());
}
HeapPairStatus sample_internal_heap_pair_since(HeapPairSample& out,
    std::uint64_t anchor_us,std::uint64_t max_elapsed_us) noexcept {
    out={};
    if(!max_elapsed_us)return out.status;
    auto const begin=esp_timer_get_time();
    if(begin<0||static_cast<std::uint64_t>(begin)<anchor_us){
        out.detail=ResourceSampleStatus::invalid_clock;return out.status=HeapPairStatus::invalid_clock;
    }
    auto const spent=static_cast<std::uint64_t>(begin)-anchor_us;
    if(spent>=max_elapsed_us){
        out.detail=ResourceSampleStatus::too_slow;return out.status=HeapPairStatus::too_slow;
    }
    return pair_at(out,max_elapsed_us-spent,begin);
}
}
