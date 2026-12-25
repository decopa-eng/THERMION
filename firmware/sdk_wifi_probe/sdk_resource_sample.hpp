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
}
