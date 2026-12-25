#pragma once
#include "thm/wifi_health.hpp"
#include "esp_netif.h"
namespace thm {
enum class WifiNetifMembership : std::uint8_t { unavailable, absent, listed };
// Historical exact lwIP list membership in TCP/IP context. Not an action
// return receipt, link readiness, attribution or permission to connect.
[[nodiscard]] WifiNetifMembership sdk_wifi_netif_membership(esp_netif_t* netif) noexcept;
// Read-only STA/netif diagnostic, for one non-deadline-critical control
// task with a live externally owned netif. Never publishes readiness.
// No credentials, AP identifiers or borrowed data escape the query.
[[nodiscard]] WifiHealthVerdict sdk_wifi_health(esp_netif_t* netif,WifiIpv4Tuple expected) noexcept;
}
