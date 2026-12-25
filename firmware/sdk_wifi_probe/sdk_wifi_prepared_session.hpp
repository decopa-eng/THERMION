#pragma once
#include "sdk_wifi_boot_preparation.hpp"
#include "sdk_wifi_teardown.hpp"
#include <optional>
namespace thm {
enum class WifiSessionBinding : std::uint8_t { fresh, bound, unavailable, quarantined };
// Isolated, boot-lifetime composition. One serialized control task and
// stable context; no radio start, attempt attribution or readiness.
// A failed binding retains its callback context, never retries or releases.
// Caller must keep the object alive through independent callback quiescence.
class SdkWifiPreparedSession final {
    std::optional<SdkWifiTeardown> teardown_{};
    WifiSessionBinding binding_{WifiSessionBinding::fresh};
public:
    SdkWifiPreparedSession() noexcept=default;
    SdkWifiPreparedSession(SdkWifiPreparedSession const&)=delete;
    SdkWifiPreparedSession& operator=(SdkWifiPreparedSession const&)=delete;
    [[nodiscard]] WifiSessionBinding bind(SdkWifiBootPreparation& boot) noexcept;
    [[nodiscard]] WifiSessionBinding binding() const noexcept {return binding_;}
    [[nodiscard]] RawWifiSample take() noexcept;
    [[nodiscard]] WifiTeardownPhase begin(std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta,bool publication_revoked) noexcept;
    [[nodiscard]] WifiTeardownPhase poll(std::uint64_t now) noexcept;
    [[nodiscard]] WifiTeardownPhase confirm_producers(WifiProducerReceipt r,std::uint64_t now) noexcept;
    void cancel() noexcept;
};
}
