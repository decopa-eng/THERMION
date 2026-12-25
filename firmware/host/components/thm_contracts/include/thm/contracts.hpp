#pragma once
#include <cstdint>
namespace thm {
inline constexpr std::uint32_t contract_revision = 1;
enum class Lifecycle : std::uint8_t { constructed, initialized, ready, running, quiescing, stopped, faulted };
enum class Result : std::uint8_t { ok, invalid_transition, clock_regressed, exhausted };
using Tick = std::uint64_t;
// Mock logical ticks only; no hardware clock or time unit is assumed.
struct ClockPort {
    void const* context;
    Tick (*read)(void const*) noexcept;
    [[nodiscard]] Tick now() const noexcept { return read(context); }
};
} // namespace thm
