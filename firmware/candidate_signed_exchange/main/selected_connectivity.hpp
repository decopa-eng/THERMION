#pragma once
#include "selected_status.hpp"

namespace thm::qualification {
// Readiness is a projection of the explicitly unconfigured selected
// profile, never a connection attempt, a trust grant or an advisory sample.
struct SelectedConnectivityReadiness {
    char const* wifi{};
    char const* transport{};
    char const* api{};
    char const* trust{};
    char const* printer{};
    char const* advisory{};
};
[[nodiscard]] constexpr SelectedConnectivityReadiness selected_connectivity_readiness(SelectedStatus state) noexcept {
    if(!selected_status_report(state))return {};
    return {"unconfigured","unavailable","unavailable","not_admitted","unconfigured","unavailable"};
}
}
