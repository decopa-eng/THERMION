#pragma once
#include "sdk_wifi_boot_preparation.hpp"
#include "sdk_wifi_teardown.hpp"
#include "sdk_wifi_start_probe.hpp"
#include "sdk_wifi_health.hpp"
#include <optional>
namespace thm {
enum class WifiSessionBinding : std::uint8_t { fresh, bound, unavailable, quarantined };
enum class WifiDiagnosticCheckpoint : std::uint8_t { unavailable, pre_init, prepared, start_observed };
// Isolated, boot-lifetime composition. One serialized control task and
// stable context; isolated first STA start candidate, no connect, attempt
// attribution or readiness. No positive raw observation before connect.
// A failed binding retains its callback context, never retries or releases.
// Caller must keep the object alive through independent callback quiescence.
class SdkWifiPreparedSession final {
    std::optional<SdkWifiTeardown> teardown_{};
    SdkWifiStartProbe start_{};
    esp_netif_t* netif_{};
    WifiSessionBinding binding_{WifiSessionBinding::fresh};
public:
    SdkWifiPreparedSession() noexcept=default;
    SdkWifiPreparedSession(SdkWifiPreparedSession const&)=delete;
    SdkWifiPreparedSession& operator=(SdkWifiPreparedSession const&)=delete;
    [[nodiscard]] WifiSessionBinding bind(SdkWifiBootPreparation& boot) noexcept;
    [[nodiscard]] WifiSessionBinding binding() const noexcept {return binding_;}
    [[nodiscard]] WifiStartPhase request_start(std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta,bool initial_producers_quiescent,bool upstream_loss_accounted) noexcept;
    [[nodiscard]] WifiStartPhase poll_start(std::uint64_t now) noexcept;
    // Diagnostic only, after an observed start. May block; no readiness.
    [[nodiscard]] WifiNetifMembership observe_netif(std::uint64_t now) noexcept;
    // Stable owner checkpoint only; no start/poll/netif query. Unexpected
    // local pending notices invalidate the start candidate, as in take().
    // Reject diagnostic timestamps earlier than the owner's last start poll.
    // This clock mismatch alone does not mutate the start owner.
    [[nodiscard]] WifiDiagnosticCheckpoint diagnostic_checkpoint(std::uint64_t now) noexcept;
    [[nodiscard]] RawWifiSample take() noexcept;
    [[nodiscard]] WifiTeardownPhase begin(std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta,bool publication_revoked) noexcept;
    [[nodiscard]] WifiTeardownPhase poll(std::uint64_t now) noexcept;
    [[nodiscard]] WifiTeardownPhase confirm_producers(WifiProducerReceipt r,std::uint64_t now) noexcept;
    void cancel() noexcept;
};
}
