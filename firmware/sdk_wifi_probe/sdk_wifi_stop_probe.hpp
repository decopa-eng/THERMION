#pragma once
#include "thm/wifi_stop_witness.hpp"
#include "esp_netif.h"
namespace thm {
// Compile-only STA stop adapter. Caller must have exclusive driver ownership,
// live expected STA netif, and already revoked application/link publication.
// Never use with AP/APSTA/NAN, shared driver, callbacks or deadline-critical
// tasks. No automatic retry, deinit, netif destruction, start or reconnect.
// Observed-down is historical negative state, not producer cessation.
class SdkWifiStopProbe final {
    esp_netif_t* const netif_;
    WifiStopWitness witness_{};
    struct Ops {
        esp_netif_t* netif;
        [[nodiscard]] bool sta_only() noexcept;
        [[nodiscard]] bool stop() noexcept;
        [[nodiscard]] bool netif_down() noexcept;
        [[nodiscard]] WifiDhcpObservation dhcp() noexcept;
    };
public:
    explicit SdkWifiStopProbe(esp_netif_t* netif) noexcept:netif_(netif){}
    SdkWifiStopProbe(SdkWifiStopProbe const&)=delete;
    SdkWifiStopProbe& operator=(SdkWifiStopProbe const&)=delete;
    [[nodiscard]] WifiStopPhase request(std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta_owner) noexcept;
    [[nodiscard]] WifiStopPhase poll(std::uint64_t now) noexcept;
    void cancel() noexcept {witness_.cancel();}
};
}
