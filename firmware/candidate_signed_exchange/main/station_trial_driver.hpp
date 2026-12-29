#pragma once
#include "nvs_wifi_profile.hpp"
#include <array>
#include <span>
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Only a locally resolved personal-network passphrase and SSID. No
// persistence, text formatting, logging, or copies in transaction state.
// The source fills this caller-owned temporary and must not retain aliases.
struct StationCredentials {
    std::array<std::uint8_t,32> ssid{};
    std::array<std::uint8_t,64> password{};
    std::size_t ssid_size{},password_size{};
};
struct StationCredentialSource {
    void* context{};
    bool (*resolve)(void*,std::uint64_t profile,StationCredentials&) noexcept{};
};
// Explicit local, one-use, volatile credential input. No persistence,
// default secret, automatic retrieval, or network ingress. The caller
// must wipe its own input buffers. One serialized owner; the borrowed
// port cannot outlive this object. Expiry is checked on access, not by
// a background timer; close/destruction also wipes the retained bytes.
class CandidateApplication;
class StationCredentialSlot final {
    friend class CandidateApplication;
    // Only the root may discard an unconsumed credential after a proven
    // pre-stage refusal. No reset API for consumed/expired/closed slots.
    static bool valid_input(std::span<std::uint8_t const>,std::span<std::uint8_t const>) noexcept;
    void discard_before_stage(std::uint64_t profile) noexcept;
    StationCredentials secret_{};
    std::uint64_t profile_{};
    candidate::NetworkTick expiry_{},created_{};
    bool attempted_{},ready_{};
    [[nodiscard]] bool resolve(std::uint64_t,StationCredentials&) noexcept;
public:
    StationCredentialSlot() noexcept=default;
    ~StationCredentialSlot();
    StationCredentialSlot(StationCredentialSlot const&)=delete;
    StationCredentialSlot& operator=(StationCredentialSlot const&)=delete;
    // Maximum 60 seconds in platform microseconds; no automatic renewal.
    [[nodiscard]] bool provision(std::uint64_t profile,std::span<std::uint8_t const> ssid,
        std::span<std::uint8_t const> password,candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] StationCredentialSource port() & noexcept;
    StationCredentialSource port() &&=delete;
    void close() noexcept;
};
// A start can have side effects even when false. Disconnect requests a
// stop, not proof of quiescence. No automatic reconnect or retries.
struct StationRadioPort {
    void* context{};
    // Original absolute deadline; SDK adapters must check fresh time
    // before each potentially mutating call, not just on return.
    bool (*start)(void*,StationCredentials const&,candidate::NetworkTick floor,
        candidate::NetworkTick deadline) noexcept{};
    bool (*disconnect)(void*) noexcept{};
};
// Independently supplied exclusive lifecycle/attempt evidence. All
// callbacks are read-only, serialized, and may not advance the shared
// NetworkStatusOwner clock. prepare must prove exclusive started STA,
// RAM storage policy, no association, no pending old producers/events,
// and no auto-reconnect. observe must attribute the original IP event to
// the exact request and configured credentials; never infer from raw
// GOT_IP alone. quiescent requires an actual producer drain fence.
struct StationTrialWitness {
    void* context{};
    bool (*prepare)(void*,candidate::WifiSetupRequest const&) noexcept{};
    std::optional<candidate::WifiTrialEvidence> (*observe)(void*) noexcept{};
    bool (*quiescent)(void*,candidate::WifiSetupRequest const&) noexcept{};
    // Optional for existing synthetic providers; required by the concrete
    // SDK witness. Bind the actual resolved SSID before the radio call.
    bool (*arm)(void*,candidate::WifiSetupRequest const&,std::span<std::uint8_t const>,
        candidate::NetworkTick) noexcept{};
};
// One attempted trial per lifetime. Borrowed ports outlive this object.
// The application/transaction owner separately checks live network identity
// at its captured tick. No credential or network authority is returned here.
class StationTrialDriver final {
    const StationCredentialSource credentials_;
    const StationRadioPort radio_;
    const StationTrialWitness witness_;
    std::optional<candidate::WifiSetupRequest> active_{};
    std::optional<candidate::WifiTrialEvidence> observed_{};
    candidate::NetworkTick started_at_{},last_tick_{};
    bool attempted_{},arm_attempted_{},radio_attempted_{},started_{},busy_{};
#ifdef THERMION_TEST_NVS
    void* test_clock_context_{};
    std::optional<candidate::NetworkTick> (*test_clock_)(void*) noexcept{};
#endif
    [[nodiscard]] std::optional<candidate::NetworkTick> tick() const noexcept;
    [[nodiscard]] bool stage(candidate::WifiSetupRequest const&) noexcept;
    [[nodiscard]] std::optional<candidate::WifiTrialEvidence> evidence() noexcept;
    [[nodiscard]] std::optional<candidate::WifiTrialEvidence> observe() noexcept;
    [[nodiscard]] bool finish(candidate::WifiSetupRequest const&) noexcept;
    [[nodiscard]] bool abort(candidate::WifiSetupRequest const&) noexcept;
public:
    StationTrialDriver(StationCredentialSource credentials,StationRadioPort radio,StationTrialWitness witness) noexcept:
        credentials_(credentials),radio_(radio),witness_(witness){}
#ifdef THERMION_TEST_NVS
    // Deterministic fault injection only, no additional target state.
    StationTrialDriver(StationCredentialSource credentials,StationRadioPort radio,StationTrialWitness witness,
        void* context,std::optional<candidate::NetworkTick> (*clock)(void*) noexcept) noexcept:
        credentials_(credentials),radio_(radio),witness_(witness),test_clock_context_(context),test_clock_(clock){}
#endif
    ~StationTrialDriver();
    StationTrialDriver(StationTrialDriver const&)=delete;
    StationTrialDriver& operator=(StationTrialDriver const&)=delete;
    [[nodiscard]] WifiTrialDriver port() & noexcept;
    WifiTrialDriver port() &&=delete;
};
// Borrowed, independently established lifecycle evidence; neither an
// SDK status query nor queue silence proves old producers drained.
struct StationLifecycleWitness {
    void* context{};
    bool (*prepare)(void*,candidate::WifiSetupRequest const&) noexcept{};
    bool (*quiescent)(void*,candidate::WifiSetupRequest const&) noexcept{};
    // A registered handle is not attached, consumed first-start evidence.
    // The optional is obtained from the same collector without advancing
    // its clock; its zero tick is valid. Deny before invoking the provider.
    [[nodiscard]] bool prepare_trial(std::optional<candidate::NetworkTick> first_start,
        candidate::WifiSetupRequest const& request) const noexcept {
        return first_start.has_value()&&context&&prepare&&quiescent&&prepare(context,request);
    }
};
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
// Actual SDK calls; exclusive started station and attempt attribution
// must be established by the separate witness before invocation. Merely
// constructing this port does not initialize/start/connect the SDK.
[[nodiscard]] StationRadioPort sdk_station_radio() noexcept;
class SdkStationEvents;
class SdkStationTrialWitness final {
    SdkStationEvents& events_;
    const StationLifecycleWitness lifecycle_;
public:
    SdkStationTrialWitness(SdkStationEvents& events,StationLifecycleWitness lifecycle) noexcept:
        events_(events),lifecycle_(lifecycle){}
    SdkStationTrialWitness(SdkStationTrialWitness const&)=delete;
    SdkStationTrialWitness& operator=(SdkStationTrialWitness const&)=delete;
    [[nodiscard]] StationTrialWitness port() & noexcept;
    StationTrialWitness port() &&=delete;
};
#endif
}
#endif
