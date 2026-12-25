#pragma once
#include "sdk_wifi_registration.hpp"
#include "sdk_wifi_stop_probe.hpp"
#include "sdk_wifi_drain_probe.hpp"
#include "thm/wifi_teardown.hpp"
namespace thm {
// Compile-only composition. The caller owns the live netif, exclusive STA
// and default loop, and revokes actual publication before begin. Neither
// attach nor raw take assigns an attempt. No start/reconnect/destroy API.
// Keep this nonmoving object alive until independent callback quiescence;
// even sequence_complete is not permission to destroy it.
class SdkWifiTeardown final {
    SdkWifiRegistration registration_;
    SdkWifiStopProbe stop_;
    SdkWifiDrainProbe drain_{};
    WifiTeardown state_{};
    struct Ops {
        SdkWifiTeardown& self;
        [[nodiscard]] bool handlers_attached() noexcept;
        [[nodiscard]] WifiRegistrationPhase close_handlers() noexcept;
        [[nodiscard]] WifiStopPhase request_stop(std::uint64_t now,std::uint64_t deadline) noexcept;
        [[nodiscard]] WifiStopPhase poll_stop(std::uint64_t now) noexcept;
        [[nodiscard]] WifiFencePhase begin_marker(std::uint64_t now,std::uint64_t deadline) noexcept;
        [[nodiscard]] WifiFencePhase poll_marker(std::uint64_t now) noexcept;
        [[nodiscard]] bool close_marker() noexcept;
    };
public:
    explicit SdkWifiTeardown(esp_netif_t* netif) noexcept:registration_(netif),stop_(netif){}
    SdkWifiTeardown(SdkWifiTeardown const&)=delete;
    SdkWifiTeardown& operator=(SdkWifiTeardown const&)=delete;
    [[nodiscard]] WifiTeardownPhase phase() const noexcept {return state_.phase();}
    [[nodiscard]] WifiRegistrationPhase attach() noexcept;
    [[nodiscard]] RawWifiSample take() noexcept;
    [[nodiscard]] RawWifiRead take_start_only() noexcept;
    [[nodiscard]] WifiTeardownPhase begin(std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta,bool publication_revoked) noexcept;
    [[nodiscard]] WifiTeardownPhase poll(std::uint64_t now) noexcept;
    [[nodiscard]] WifiTeardownPhase confirm_producers(WifiProducerReceipt r,std::uint64_t now) noexcept;
    void cancel() noexcept;
};
}
