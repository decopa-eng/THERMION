#pragma once
#include "thm/wifi_raw_inbox.hpp"
#include "freertos/FreeRTOS.h"
#include "esp_event.h"
#include "esp_netif.h"
namespace thm {
// SDK task-context collector only; no registration, radio, transport or
// link authority. A context and expected interface must remain alive until
// independently established unregister/drain/quiescence. SDK events do not
// identify THERMION attempt generations; this collector never invents one.
// One consumer; each read is a historical snapshot, not a readiness lease.
class SdkWifiInbox final {
    esp_netif_t* const expected_;
    portMUX_TYPE lock_=portMUX_INITIALIZER_UNLOCKED;
    WifiRawInbox inbox_{};
    void publish(RawWifiNotice notice) noexcept;
public:
    explicit SdkWifiInbox(esp_netif_t* expected) noexcept;
    SdkWifiInbox(SdkWifiInbox const&)=delete;
    SdkWifiInbox& operator=(SdkWifiInbox const&)=delete;
    static void callback(void* context,esp_event_base_t base,std::int32_t event,void* data) noexcept;
    [[nodiscard]] RawWifiSample take() noexcept;
    [[nodiscard]] RawWifiRead take_start_only() noexcept;
    // External loss signal or shutdown; permanent for this instance.
    void retire() noexcept;
};
}
