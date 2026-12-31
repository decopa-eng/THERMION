#pragma once
#include <cstdint>
#include <limits>

namespace thm::qualification {
inline constexpr std::uint64_t selected_boot_heap_budget_us=10000;
static_assert(std::numeric_limits<unsigned>::max()>=selected_boot_heap_budget_us);

struct SelectedBootHeapElapsed {
    unsigned internal_us{},dma_us{},pair_us{};
};

// Absolute SDK timer values remain wide. Only validated differences
// inside the shared 10 ms diagnostic budget may enter the narrow printer.
// Refuse malformed or over-budget observations as a whole, never wrap or
// publish just one pool. Valid observations preserve the original decimals.
constexpr bool selected_boot_heap_elapsed(std::uint64_t internal_begin,
    std::uint64_t internal_end,std::uint64_t dma_begin,std::uint64_t dma_end,
    SelectedBootHeapElapsed& out) noexcept {
    out={};
    if(internal_begin>internal_end||internal_end>dma_begin||dma_begin>dma_end)
        return false;
    const auto elapsed=dma_end-internal_begin;
    if(elapsed>selected_boot_heap_budget_us)return false;
    out={static_cast<unsigned>(internal_end-internal_begin),
         static_cast<unsigned>(dma_end-dma_begin),static_cast<unsigned>(elapsed)};
    return true;
}
}
