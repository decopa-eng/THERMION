#pragma once
#include <cstdint>
#include <optional>
namespace thm {
inline constexpr std::uint32_t contract_revision = 2;
enum class Lifecycle : std::uint8_t { constructed, initialized, ready, running, quiescing, stopped, faulted };
enum class Result : std::uint8_t { ok, invalid_transition, clock_regressed, exhausted };
using Tick = std::uint64_t;
// Mock logical ticks only; no hardware clock or time unit is assumed.
struct ClockPort {
    void const* context{};
    Tick (*read)(void const*) noexcept{};
    [[nodiscard]] bool valid() const noexcept { return context != nullptr && read != nullptr; }
    [[nodiscard]] std::optional<Tick> now() const noexcept {
        if (!valid()) return std::nullopt;
        return read(context);
    }
};
} // namespace thm
