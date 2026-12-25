#pragma once
#include <cstddef>
#include <cstdint>
inline constexpr std::uint32_t MALLOC_CAP_INTERNAL=1U<<11U;
inline constexpr std::uint32_t MALLOC_CAP_8BIT=1U<<2U;
inline constexpr std::uint32_t MALLOC_CAP_DMA=1U<<3U;
struct multi_heap_info_t {
    std::size_t total_free_bytes{},total_allocated_bytes{},largest_free_block{},minimum_free_bytes{};
    std::size_t allocated_blocks{},free_blocks{},total_blocks{};
};
extern "C" void heap_caps_get_info(multi_heap_info_t*,std::uint32_t);
