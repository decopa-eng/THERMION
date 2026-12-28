#pragma once
#include "esp_netif.h"
#include <cstdint>
namespace thm {
enum class WifiBootResult : std::uint8_t {
    fresh, denied, already_claimed, netif_init_failed, loop_failed,
    driver_failed, storage_failed, mode_failed, allocation_failed,
    attach_failed, handlers_failed, prepared
};
// Isolated boot preparation, NOT an admitted provider. One lifetime owner
// must exclude all other SDK initializers/control tasks externally.
// No adoption, start, credentials, connect, retry or destructive rollback.
// On failure retain any acquired global resources for boot lifetime.
// A prepared netif is NOT an attributed link or publication authority.
class SdkWifiPreparedSession;
namespace qualification { class SdkStationLifecycle; }
class SdkWifiBootPreparation final {
    friend class SdkWifiPreparedSession;
    friend class qualification::SdkStationLifecycle;
    esp_netif_t* netif_{};
    WifiBootResult result_{WifiBootResult::fresh};
    // Only the nonmoving session composition may consume the resource.
    [[nodiscard]] esp_netif_t* consume() noexcept {
        if(result_!=WifiBootResult::prepared)return nullptr;
        auto* p=netif_;netif_=nullptr;return p;
    }
public:
    SdkWifiBootPreparation() noexcept=default;
    SdkWifiBootPreparation(SdkWifiBootPreparation const&)=delete;
    SdkWifiBootPreparation& operator=(SdkWifiBootPreparation const&)=delete;
    [[nodiscard]] WifiBootResult prepare(bool exclusive_boot_owner) noexcept;
    [[nodiscard]] WifiBootResult result() const noexcept {return result_;}
    [[nodiscard]] bool available() const noexcept {
        return result_==WifiBootResult::prepared&&netif_!=nullptr;
    }
};
}
