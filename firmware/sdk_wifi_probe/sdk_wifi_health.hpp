#pragma once
#include "thm/wifi_health.hpp"
#include "esp_netif.h"
namespace thm {
// Read-only STA/netif diagnostic, for one non-deadline-critical control
// task with a live externally owned netif. Never publishes readiness.
// No credentials, AP identifiers or borrowed data escape the query.
[[nodiscard]] WifiHealthVerdict sdk_wifi_health(esp_netif_t* netif,WifiIpv4Tuple expected) noexcept;
}
