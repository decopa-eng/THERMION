#pragma once
#include "thm/wifi_setup.hpp"
#if defined(ESP_PLATFORM)
#include "nvs.h"
#elif defined(THERMION_TEST_NVS)
#include "../nvs_test_api.hpp"
#endif
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Borrowed exclusive trial owner. Stage may have side effects even on
// failure. Abort must quiesce that exact trial, without rewriting profile
// storage; finish releases trial bookkeeping after a durable commit,
// without asserting a live association. Caller owns its lifetime.
struct WifiTrialDriver {
    void* context{};
    bool (*stage)(void*,candidate::WifiSetupRequest const&) noexcept{};
    std::optional<candidate::WifiTrialEvidence> (*observe)(void*) noexcept{};
    bool (*finish)(void*,candidate::WifiSetupRequest const&) noexcept{};
    bool (*abort)(void*,candidate::WifiSetupRequest const&) noexcept{};
};
// Existing exclusive initialized thm_local/wifi_profile namespace only.
// Stores an opaque profile reference, NEVER SSID/password or keys.
// No initialization, erase, repair, automatic reconnection or SDK radio
// ownership. All calls serialized, borrowed driver outlives this object.
class NvsWifiProfileBackend final {
    const WifiTrialDriver driver_;
    nvs_handle_t handle_{};
    std::optional<candidate::WifiSetupRequest> active_{};
    std::optional<candidate::WifiProfileRecord> previous_{};
    bool attempted_{},busy_{};
#ifdef THERMION_TEST_NVS
    void* test_clock_context_{};
    std::optional<candidate::NetworkTick> (*test_clock_)(void*) noexcept{};
#endif
    [[nodiscard]] bool within_commit_deadline(std::optional<candidate::NetworkTick>& floor,
        candidate::NetworkTick deadline) const noexcept;
    [[nodiscard]] static std::optional<candidate::WifiProfileRecord> read_raw(nvs_handle_t) noexcept;
    [[nodiscard]] std::optional<candidate::WifiProfileRecord> read() noexcept;
    [[nodiscard]] bool stage(candidate::WifiSetupRequest const&) noexcept;
    [[nodiscard]] std::optional<candidate::WifiTrialEvidence> trial() noexcept;
    [[nodiscard]] bool commit(candidate::WifiSetupRequest const&,candidate::WifiProfileRecord,candidate::WifiProfileRecord) noexcept;
    [[nodiscard]] bool abort(candidate::WifiSetupRequest const&) noexcept;
    void close_raw() noexcept;
public:
    explicit NvsWifiProfileBackend(WifiTrialDriver driver={}) noexcept:driver_(driver){}
#ifdef THERMION_TEST_NVS
    // Native deterministic clock only. The SDK always samples platform time.
    NvsWifiProfileBackend(WifiTrialDriver driver,void* context,
        std::optional<candidate::NetworkTick> (*clock)(void*) noexcept) noexcept:
        driver_(driver),test_clock_context_(context),test_clock_(clock){}
#endif
    ~NvsWifiProfileBackend();
    NvsWifiProfileBackend(NvsWifiProfileBackend const&)=delete;
    NvsWifiProfileBackend& operator=(NvsWifiProfileBackend const&)=delete;
    // Fresh read-only durable selection, no initialization or mutation.
    // Caller must maintain exclusive profile/flash ownership.
    [[nodiscard]] static std::optional<candidate::WifiProfileRecord> read_existing() noexcept;
    [[nodiscard]] bool open_existing(bool local_approval) noexcept;
    [[nodiscard]] candidate::WifiSetupBackend backend() & noexcept;
    candidate::WifiSetupBackend backend() &&=delete;
    void close() noexcept;
};
}
#endif
