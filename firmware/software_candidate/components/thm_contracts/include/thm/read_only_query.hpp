#pragma once
#include <cstdint>
#include <string_view>
namespace thm::candidate {
// Shared fixed printer query paths, not arbitrary URL or command input.
enum class ReadOnlyQuery : std::uint8_t { prusalink_status, moonraker_status };
inline constexpr std::string_view prusalink_query="/api/v1/status";
inline constexpr std::string_view moonraker_query="/printer/objects/query?webhooks=state&print_stats=state&virtual_sdcard=progress";
[[nodiscard]] constexpr std::string_view read_only_query_path(ReadOnlyQuery query) noexcept {
    switch(query){
    case ReadOnlyQuery::prusalink_status:return prusalink_query;
    case ReadOnlyQuery::moonraker_status:return moonraker_query;
    }
    return {};
}
}
