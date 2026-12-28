#pragma once
#ifdef ESP_PLATFORM
#include "station_network_events.hpp"
#include "station_trial_driver.hpp"
#include "sdk_wifi_boot_preparation.hpp"
#include "sdk_wifi_start_probe.hpp"
namespace thm::qualification {
// Nonmoving boot-lifetime composition. Reuses the existing one-shot
// SDK initialization and start probe. External owner must exclude other
// SDK users and account for upstream event loss for the entire lifetime.
// No destruction after registration, no automatic reinitialization,
// reconnect, deinit, or positive teardown witness. Keep this object in
// boot-lifetime storage even on a partial SDK failure.
class SdkStationLifecycle final {
    thm::SdkWifiBootPreparation boot_{};
    thm::SdkWifiStartProbe start_{};
    std::optional<SdkStationEvents> events_{};
    candidate::NetworkTick const max_age_;
    bool attempted_{},admitted_{},retired_{};
    [[nodiscard]] bool trial_ready(candidate::WifiSetupRequest const&) noexcept;
public:
    explicit SdkStationLifecycle(candidate::NetworkTick maximum_age) noexcept:max_age_(maximum_age){}
    SdkStationLifecycle(SdkStationLifecycle const&)=delete;
    SdkStationLifecycle& operator=(SdkStationLifecycle const&)=delete;
    // Separate owner turns: initialize/register, request, poll. No SDK
    // operation occurs on a denied request. Fresh first start is not IP.
    [[nodiscard]] bool prepare(bool exclusive_boot_owner) noexcept;
    [[nodiscard]] thm::WifiStartPhase request_start(candidate::NetworkTick duration,
        bool exclusive_sta,bool initial_producers_quiescent,bool upstream_loss_accounted) noexcept;
    [[nodiscard]] thm::WifiStartPhase poll_start() noexcept;
    [[nodiscard]] SdkStationEvents* events() noexcept{return events_?&*events_:nullptr;}
    [[nodiscard]] StationLifecycleWitness witness() & noexcept;
    StationLifecycleWitness witness() &&=delete;
    // Only invalidate publication. Disconnect is not proof of producer
    // cessation; actual stop/drain qualification remains a separate step.
    void retire() noexcept;
};
}
#endif
