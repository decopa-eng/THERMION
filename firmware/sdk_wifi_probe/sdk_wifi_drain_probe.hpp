#pragma once
#include "thm/wifi_drain_fence.hpp"
#include "esp_event.h"
#include "freertos/FreeRTOS.h"
namespace thm {
// One-shot ordered marker on externally owned default loop. Does not stop
// producers or prove they stopped. Boot-lifetime marker allocator reserves IDs; caller establishes
// producer/handler prerequisites, keeps object alive through actual callback
// quiescence. Control task only, not callbacks or deadline-critical tasks.
// No retry of an ambiguous handle; no automatic destructor cleanup.
class SdkWifiDrainProbe final {
    WifiDrainFence fence_{};
    portMUX_TYPE lock_=portMUX_INITIALIZER_UNLOCKED;
    esp_event_handler_instance_t handler_{};
    bool uncertain_{};
    static void callback(void*,esp_event_base_t,std::int32_t,void*) noexcept;
public:
    SdkWifiDrainProbe() noexcept=default;
    SdkWifiDrainProbe(SdkWifiDrainProbe const&)=delete;
    SdkWifiDrainProbe& operator=(SdkWifiDrainProbe const&)=delete;
    [[nodiscard]] WifiFencePhase begin(std::uint64_t now,std::uint64_t deadline,
        bool producers_quiescent,bool handlers_closed) noexcept;
    [[nodiscard]] WifiFencePhase poll(std::uint64_t now) noexcept;
    // Successful removal only, NOT permission to destroy or reconnect.
    [[nodiscard]] bool close() noexcept;
};
}
