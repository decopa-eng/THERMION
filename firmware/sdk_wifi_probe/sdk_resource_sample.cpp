#include "sdk_resource_sample.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
namespace thm {
namespace {
// Write directly to caller-owned synchronous storage instead of returning
// a full ResourceSample temporary. Individual rejected samples preserve
// their existing timestamp disposition, but never expose metrics.
ResourceSampleStatus sample_heap_at(ResourceSample& out,std::uint32_t caps,
    std::uint64_t max_elapsed_us,std::int64_t begin) noexcept {
    out={};
    if(begin<0)return out.status=ResourceSampleStatus::invalid_clock;
    multi_heap_info_t info{};
    heap_caps_get_info(&info,caps);
    auto const end=esp_timer_get_time();
    if(end<begin)return out.status=ResourceSampleStatus::invalid_clock;
    const auto first=static_cast<std::uint64_t>(begin);
    const auto last=static_cast<std::uint64_t>(end);
    out.began_us=first;out.ended_us=last;
    if(last-first>max_elapsed_us)return out.status=ResourceSampleStatus::too_slow;
    if(info.largest_free_block>info.total_free_bytes||
       info.minimum_free_bytes>info.total_free_bytes)
        return out.status=ResourceSampleStatus::inconsistent;
    out.free_bytes=info.total_free_bytes;
    out.allocated_bytes=info.total_allocated_bytes;
    out.largest_free_block=info.largest_free_block;
    out.minimum_free_bytes=info.minimum_free_bytes;
    return out.status=ResourceSampleStatus::sampled;
}
ResourceSample sample_heap(std::uint32_t caps,std::uint64_t max_elapsed_us) noexcept {
    ResourceSample out{};
    if(max_elapsed_us)(void)sample_heap_at(out,caps,max_elapsed_us,esp_timer_get_time());
    return out;
}
}
ResourceSample sample_internal_heap(std::uint64_t max_elapsed_us) noexcept {
    return sample_heap(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT,max_elapsed_us);
}
ResourceSample sample_internal_dma_heap(std::uint64_t max_elapsed_us) noexcept {
    return sample_heap(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT,max_elapsed_us);
}
namespace {
// A sequential query may have populated the first owned slot. On any
// failure, retire both slots before returning the precise disposition.
[[gnu::noinline]] HeapPairStatus pair_failure(HeapPairSample& out,HeapPairStatus status,
    ResourceSampleStatus detail) noexcept {
    out={};out.detail=detail;return out.status=status;
}
HeapPairStatus pair_at(HeapPairSample& out,std::uint64_t max_elapsed_us,std::int64_t first) noexcept {
    const auto internal=sample_heap_at(out.internal,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT,max_elapsed_us,first);
    if(internal!=ResourceSampleStatus::sampled)
        return pair_failure(out,HeapPairStatus::internal_failed,internal);
    auto const consumed=out.internal.ended_us-out.internal.began_us;
    // Do not start another SDK query if the first consumed the budget.
    if(consumed>=max_elapsed_us)
        return pair_failure(out,HeapPairStatus::too_slow,ResourceSampleStatus::too_slow);
    auto const start=esp_timer_get_time();
    if(start<0)
        return pair_failure(out,HeapPairStatus::dma_failed,ResourceSampleStatus::invalid_clock);
    auto const second=static_cast<std::uint64_t>(start);
    if(second<out.internal.ended_us)
        return pair_failure(out,HeapPairStatus::invalid_clock,ResourceSampleStatus::invalid_clock);
    auto const spent=second-out.internal.began_us;
    // A preemption or scheduling gap counts against the shared budget.
    // Do not begin heap traversal when the deadline has already arrived.
    if(spent>=max_elapsed_us)
        return pair_failure(out,HeapPairStatus::too_slow,ResourceSampleStatus::too_slow);
    auto const dma=sample_heap_at(out.dma,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT,
                                  max_elapsed_us-spent,start);
    if(dma!=ResourceSampleStatus::sampled)
        return pair_failure(out,dma==ResourceSampleStatus::too_slow?
            HeapPairStatus::too_slow:HeapPairStatus::dma_failed,dma);
    out.detail=ResourceSampleStatus::sampled;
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
    const auto begin=esp_timer_get_time();
    if(begin<0||static_cast<std::uint64_t>(begin)<anchor_us){
        out.detail=ResourceSampleStatus::invalid_clock;return out.status=HeapPairStatus::invalid_clock;
    }
    const auto spent=static_cast<std::uint64_t>(begin)-anchor_us;
    if(spent>=max_elapsed_us){
        out.detail=ResourceSampleStatus::too_slow;return out.status=HeapPairStatus::too_slow;
    }
    return pair_at(out,max_elapsed_us-spent,begin);
}
}
