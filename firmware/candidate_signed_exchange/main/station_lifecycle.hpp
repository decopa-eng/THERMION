#pragma once
#ifdef ESP_PLATFORM
#include "station_network_events.hpp"
#include "station_trial_driver.hpp"
#include "sdk_wifi_boot_preparation.hpp"
#include "sdk_wifi_start_probe.hpp"
#include "sdk_wifi_stop_probe.hpp"
#include "sdk_wifi_drain_probe.hpp"
#include "thm/wifi_teardown.hpp"
namespace thm::qualification {
// Nonmoving boot-lifetime composition. Reuses the existing one-shot
// SDK initialization and start probe. External owner must exclude other
// SDK users and account for upstream event loss for the entire lifetime.
// No destruction after registration, no automatic reinitialization,
// reconnect or deinit. Keep in boot-lifetime storage even on partial
// failure or historical teardown completion; never infer safe destruction.
class SdkStationApplication;
class SdkStationLifecycle final {
    friend class SdkStationApplication;
    thm::SdkWifiBootPreparation boot_{};
    thm::SdkWifiStartProbe start_{};
    std::optional<SdkStationEvents> events_{};
    std::optional<thm::SdkWifiStopProbe> stop_{};
    thm::SdkWifiDrainProbe drain_{};
    thm::WifiTeardown teardown_{};
    candidate::NetworkTick const max_age_;
    const StationOwnerWake wake_;
    bool attempted_{},admitted_{},retired_{},application_claimed_{};
    // A claim is consumed for the boot lifetime, even on failed binding.
    [[nodiscard]] SdkStationEvents* claim_application() noexcept;
    [[nodiscard]] bool trial_ready(candidate::WifiSetupRequest const&) noexcept;
    // Composition owner freezes the deadline before retiring the root.
    // Even an expired budget still retires publication/handlers, but
    // cannot authorize a subsequent radio stop.
    [[nodiscard]] thm::WifiTeardownPhase begin_teardown_until(std::uint64_t attempt,
        std::optional<candidate::NetworkTick> start,std::optional<candidate::NetworkTick> deadline,
        bool exclusive_sta,bool consumers_retired) noexcept;
    struct TeardownOps {
        SdkStationLifecycle& self;
        [[nodiscard]] bool handlers_attached() noexcept;
        [[nodiscard]] thm::WifiRegistrationPhase close_handlers() noexcept;
        [[nodiscard]] thm::WifiStopPhase request_stop(std::uint64_t,std::uint64_t) noexcept;
        [[nodiscard]] thm::WifiStopPhase poll_stop(std::uint64_t) noexcept;
        [[nodiscard]] thm::WifiFencePhase begin_marker(std::uint64_t,std::uint64_t) noexcept;
        [[nodiscard]] thm::WifiFencePhase poll_marker(std::uint64_t) noexcept;
        [[nodiscard]] bool close_marker() noexcept;
    };
public:
    explicit SdkStationLifecycle(candidate::NetworkTick maximum_age,StationOwnerWake wake={}) noexcept:
        max_age_(maximum_age),wake_(wake){}
    SdkStationLifecycle(SdkStationLifecycle const&)=delete;
    SdkStationLifecycle& operator=(SdkStationLifecycle const&)=delete;
    // Separate owner turns: initialize/register, request, poll. No SDK
    // operation occurs on a denied request. Fresh first start is not IP.
    [[nodiscard]] bool prepare(bool exclusive_boot_owner) noexcept;
    [[nodiscard]] thm::WifiStartPhase request_start(candidate::NetworkTick duration,
        bool exclusive_sta,bool initial_producers_quiescent,bool upstream_loss_accounted) noexcept;
    [[nodiscard]] thm::WifiStartPhase poll_start() noexcept;
    [[nodiscard]] SdkStationEvents* events() noexcept{return events_?&*events_:nullptr;}
    // Only the actual attached collector from this admitted first start.
    [[nodiscard]] SdkStationEvents* ready_events() noexcept;
    [[nodiscard]] StationLifecycleWitness witness() & noexcept;
    StationLifecycleWitness witness() &&=delete;
    // Explicit asynchronous shutdown after retiring the application and
    // all network consumers. The caller retains exclusive SDK ownership.
    // No positive producer proof from SDK stop, netif-down or queue silence.
    [[nodiscard]] thm::WifiTeardownPhase begin_teardown(std::uint64_t attempt,
        candidate::NetworkTick duration,bool exclusive_sta,bool consumers_retired) noexcept;
    [[nodiscard]] thm::WifiTeardownPhase poll_teardown() noexcept;
    // The external producer source must sample actual quiescence at the
    // supplied current tick, not relabel a prior receipt.
    using ProducerSource=thm::WifiProducerReceipt (*)(void*,candidate::NetworkTick) noexcept;
    [[nodiscard]] thm::WifiTeardownPhase confirm_producers(void*,ProducerSource) noexcept;
    void cancel_teardown() noexcept;
    [[nodiscard]] thm::WifiTeardownPhase teardown_phase() const noexcept{return teardown_.phase();}
    // Only invalidate publication, not stop/deinit or producer cessation.
    void retire() noexcept;
};
}
#endif
