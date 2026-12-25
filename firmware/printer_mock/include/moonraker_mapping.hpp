#pragma once
#include "printer_observation.hpp"
#include <string_view>
namespace thm::printer_mock {
inline constexpr std::uint32_t moonraker_mapping_revision=1;
// Predecoded public fields; timestamps already correlated to the local clock.
struct MoonrakerPatch {
    std::optional<Sample<std::string_view>> print_stats_state{};
    std::optional<Sample<double>> temperature_celsius{};
    std::uint64_t temperature_sensor{};
};
[[nodiscard]] Patch map_moonraker(MoonrakerPatch const&,std::uint64_t selected_sensor) noexcept;
}
