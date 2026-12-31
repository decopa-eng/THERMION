#pragma once
#include <cstddef>
#include <cstdint>
namespace thm {
enum class ResourceSampleStatus : std::uint8_t { invalid_budget, invalid_clock, too_slow, inconsistent, sampled };
// Global internal 8-bit-capable heap, NOT Wi-Fi-only allocation or CPU usage.
// Per-heap aggregate is not an atomic system-wide snapshot. Minimum is the
// sum of historical per-heap minima, not a simultaneous global minimum.
struct ResourceSample {
    ResourceSampleStatus status{ResourceSampleStatus::invalid_budget};
    std::uint64_t began_us{},ended_us{};
    std::size_t free_bytes{},allocated_bytes{},largest_free_block{},minimum_free_bytes{};
};
// Diagnostics task only; never from an ISR, callback, locked section or
// deadline-critical control task. Budget detects an overrun after the call;
// it does not bound SDK heap traversal or scheduling delays. No allocation,
// log, timer creation, min reset, or control authority in this adapter.
[[nodiscard]] ResourceSample sample_internal_heap(std::uint64_t max_elapsed_us) noexcept;
// Exact INTERNAL & DMA & 8BIT capability intersection. This is a subset
// of the internal 8-bit pool, NOT additional memory.
[[nodiscard]] ResourceSample sample_internal_dma_heap(std::uint64_t max_elapsed_us) noexcept;
enum class HeapPairStatus : std::uint8_t {
    invalid_budget, internal_failed, dma_failed, invalid_clock, too_slow, sampled
};
// Sequential observations with separate brackets, never an atomic snapshot.
// Do not sum these overlapping pools or require simultaneous subset totals.
struct HeapPairSample {
    HeapPairStatus status{HeapPairStatus::invalid_budget};
    ResourceSampleStatus detail{ResourceSampleStatus::invalid_budget};
    ResourceSample internal{};
    ResourceSample dma{};
};
// Check the remaining whole-pair budget before the second heap query,
// and detect an overrun after SDK return. Neither query is preempted.
// The caller exclusively owns out for this synchronous call; do not
// observe it concurrently or from an SDK callback. Output contains no
// partial metrics on failure; both slots are reset before return.
[[nodiscard]] HeapPairStatus sample_internal_heap_pair(HeapPairSample& out,
    std::uint64_t max_elapsed_us) noexcept;
// Absolute stage anchor in the same ESP Timer domain. Charge any delay
// before the first traversal; no traversal at an exhausted deadline.
[[nodiscard]] HeapPairStatus sample_internal_heap_pair_since(HeapPairSample& out,
    std::uint64_t anchor_us,std::uint64_t max_elapsed_us) noexcept;
}
