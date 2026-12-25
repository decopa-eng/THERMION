#pragma once
#include "thm/mock_wifi.hpp"
#include <array>
namespace thm {
// Serialized provider-boundary witness, NOT an SDK callback queue.
// Attribution must be established by the caller, never guessed by sampling
// the current attempt. Cleanup needs an explicit quiescence witness.
enum class WifiIngressResult : std::uint8_t { queued, ignored, lost, unavailable };
class MockWifiIngress final {
    MockWifi owner_;
    static constexpr std::size_t capacity_=4;
    std::array<LinkEvent,capacity_> pending_{};
    std::size_t head_{},count_{};
    void clear() noexcept;
    void lose() noexcept;
public:
    explicit MockWifiIngress(LinkPolicy p) noexcept : owner_(p) {}
    MockWifiIngress(MockWifiIngress const&)=delete;
    MockWifiIngress& operator=(MockWifiIngress const&)=delete;
    [[nodiscard]] LinkResult start(Tick now) noexcept;
    [[nodiscard]] WifiIngressResult post(LinkEvent e) noexcept;
    void notify_loss() noexcept;
    // Process at most one event after evaluating timeout.
    [[nodiscard]] LinkResult service(Tick now) noexcept;
    // Service with the current monotonic tick before publishing. No
    // publishable observation while queued events remain; consumers must
    // not reuse a cached observation. Exact ready replay never queues.
    [[nodiscard]] std::optional<LinkView> observation() const noexcept;
    [[nodiscard]] LinkPhase phase() const noexcept {return owner_.view().phase;}
    [[nodiscard]] std::size_t pending() const noexcept {return count_;}
    // Synthetic witness, not proof of actual SDK drain.
    [[nodiscard]] LinkResult cleanup_complete(std::uint64_t attempt,bool quiescent,Tick now) noexcept;
    void stop() noexcept;
};
}
