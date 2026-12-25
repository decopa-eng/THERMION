#pragma once
#include <cstdint>
namespace thm {
enum class WifiStartPhase : std::uint8_t { fresh, checked_mode, checking_return, start_returned, failed, start_observed };
// One-shot isolated STA start request; not association, readiness or evidence
// that default SDK event handlers ran. External exclusive ownership must
// persist; caller clock checks cannot bound blocking SDK operation duration.
class SdkWifiStartProbe final {
    std::uint64_t last_{},deadline_{};
    WifiStartPhase phase_{WifiStartPhase::fresh};
public:
    SdkWifiStartProbe() noexcept=default;
    SdkWifiStartProbe(SdkWifiStartProbe const&)=delete;
    SdkWifiStartProbe& operator=(SdkWifiStartProbe const&)=delete;
    [[nodiscard]] WifiStartPhase phase() const noexcept {return phase_;}
    // Read-only clock floor for a diagnostic observation; not readiness.
    [[nodiscard]] bool clock_not_before(std::uint64_t now) const noexcept {return now>=last_;}
    [[nodiscard]] WifiStartPhase request(std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta,bool initial_producers_quiescent,bool upstream_loss_accounted) noexcept;
    [[nodiscard]] WifiStartPhase poll(std::uint64_t now,bool start_notice=false) noexcept;
    void invalidate() noexcept {phase_=WifiStartPhase::failed;}
};
}
