#pragma once
#include <cstdint>
struct netif { std::uint8_t num{}; };
#define netif_get_index(n) static_cast<std::uint8_t>((n)->num+1U)
extern "C" netif* netif_get_by_index(std::uint8_t);
