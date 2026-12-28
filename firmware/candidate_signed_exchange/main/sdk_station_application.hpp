#pragma once
#ifdef ESP_PLATFORM
#include "candidate_application.hpp"
#include "station_lifecycle.hpp"
namespace thm::qualification {
// Stable boot-lifetime composition of existing providers, not an admitted
// physical product. One serialized, non-reentrant owner. The lifecycle,
// local storage and approval sources must outlive this object. Neither
// construction nor binding initializes NVS or starts the station.
// Application consumers must not retain/use the returned pointer across
// close/shutdown. Keep registered lifecycle context alive through reboot.
struct SdkStationApplicationConfig {
    thm::MockSafetyConfig safety{};
    thm::NumericMockConfig numeric{};
    candidate::NetworkTick status_age{};
    std::uint64_t diagnostic_session{};
    CandidateLocalStorage storage{};
    candidate::ImageTrustPolicy image_policy{};
    candidate::WifiSetupApproval approval{};
    candidate::NetworkTick maximum_setup_duration{},maximum_trial_age{};
    OtaTargetInspectionPort ota_target{}; // borrowed, outlives root
    WifiStoredCredentialSource stored_credentials{}; // optional trusted local key authority
    LanTlsTrustPort printer_tls_trust{}; // optional independently provisioned authority, outlives root
};
class SdkStationApplication final {
    SdkStationLifecycle& lifecycle_;
    StationCredentialSlot credentials_{};
    std::optional<SdkStationTrialWitness> witness_{};
    std::optional<StationTrialDriver> trial_{};
    std::optional<NvsWifiProfileBackend> profile_{};
    std::optional<CandidateApplication> app_{};
    bool attempted_{},closed_{},owns_lifecycle_{};
public:
    explicit SdkStationApplication(SdkStationLifecycle& lifecycle) noexcept:lifecycle_(lifecycle){}
    SdkStationApplication(SdkStationApplication const&)=delete;
    SdkStationApplication& operator=(SdkStationApplication const&)=delete;
    ~SdkStationApplication();
    [[nodiscard]] bool bind_existing(SdkStationApplicationConfig const&,bool local_approval) noexcept;
    [[nodiscard]] CandidateApplication* application() noexcept;
    // Revocable root gate, available only for the exact live committed
    // identity. Never export the raw collector or a reusable lease.
    [[nodiscard]] candidate::NetworkStatusPort network() noexcept;
    // One owner-scheduled non-actuating network turn; no implicit start.
    [[nodiscard]] CandidateNetworkTurn poll_network_turn() noexcept;
    // Explicit non-actuating local STOP, independent of display and timer.
    [[nodiscard]] thm::LocalStopStatus local_stop() noexcept;
    // Read-only local presentation, unavailable while unbound/closed.
    [[nodiscard]] CandidateLocalDisplay local_dashboard() noexcept;
    // Close root before NVS and retire publication; no implicit SDK stop.
    void close() noexcept;
    // Only this composition knows its root is closed. Other external
    // consumers must also be retired and exclusive ownership maintained.
    // Explicit recovery teardown only after observed sticky root loss.
    // Refused preconditions do not start teardown or close a healthy root.
    // Sequence completion is historical: only a new independently
    // admitted boot can restore Wi-Fi, never reuse this binding or port.
    [[nodiscard]] thm::WifiTeardownPhase begin_recovery_shutdown(std::uint64_t attempt,
        candidate::NetworkTick duration,bool local_approval,bool exclusive_sta,bool other_consumers_retired) noexcept;
    [[nodiscard]] thm::WifiTeardownPhase begin_shutdown(std::uint64_t attempt,
        candidate::NetworkTick duration,bool exclusive_sta,bool other_consumers_retired) noexcept;
};
}
#endif
