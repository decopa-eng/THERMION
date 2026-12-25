#pragma once
#include "thm/mock_wifi_ingress.hpp"
#include "thm/wifi_health.hpp"
namespace thm {
// Independently attributed diagnostic result. Its time interval must bound
// the entire provider query, not merely the time at which it was delivered.
struct WifiHealthEvidence {
    std::uint64_t attempt{};
    Tick started{},finished{};
    WifiIpv4Tuple expected{};
    WifiHealthVerdict verdict{WifiHealthVerdict::revoke};
};
// Serialized, synthetic composition around the existing sole link owner.
// No raw SDK attribution or radio operations. Health evidence is a negative
// guard, never a source of association/IP readiness or continuous liveness.
// Consumers must use the returned observation in the same serialized turn;
// historical copies cannot be revoked in place and must not be cached.
class MockWifiSupervision final {
    MockWifiIngress ingress_;
    Tick const max_age_;
    std::uint64_t attempt_{};
    Tick attempt_started_{},last_finished_{};
    std::optional<WifiIpv4Tuple> expected_{};
    std::optional<Tick> until_{};
    void clear_health() noexcept;
    void lose() noexcept;
    void sync(std::optional<LinkView> const& view,Tick now) noexcept;
    [[nodiscard]] bool valid_sample(WifiHealthEvidence const& sample,Tick now) const noexcept;
public:
    explicit MockWifiSupervision(LinkPolicy p,Tick max_age) noexcept
        : ingress_(p),max_age_(max_age) {}
    MockWifiSupervision(MockWifiSupervision const&)=delete;
    MockWifiSupervision& operator=(MockWifiSupervision const&)=delete;
    [[nodiscard]] LinkResult start(Tick now) noexcept;
    // IP tuple is required only for a current attributed IP-ready event.
    [[nodiscard]] WifiIngressResult post(LinkEvent event,
        std::optional<WifiIpv4Tuple> tuple=std::nullopt) noexcept;
    [[nodiscard]] std::optional<LinkView> service(Tick now,
        std::optional<WifiHealthEvidence> sample=std::nullopt) noexcept;
    void notify_loss() noexcept;
    [[nodiscard]] LinkResult cleanup_complete(std::uint64_t attempt,bool quiescent,Tick now) noexcept;
    void stop() noexcept;
};
}
