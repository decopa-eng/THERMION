#pragma once
#include "thm/network_mock_contracts.hpp"
namespace thm {
// Serialized fixture. One attempt owns one synthetic resource until explicit
// matching teardown completion. No sockets, SDK calls, queues or allocations.
class MockWifi final {
    LinkPolicy policy_;
    LinkPhase phase_{LinkPhase::idle};
    std::optional<Tick> now_{}, deadline_{};
    // Attempt identity is the bounded attempt count; accepted event is phase-derived.
    std::uint32_t attempts_{};
    Tick next_delay_{};
    bool cleanup_{}, terminal_{}, bad_clock_{};
    bool time(Tick now) noexcept;
    bool schedule(Tick now, Tick delay) noexcept;
    void retire(bool terminal) noexcept;
    LinkResult begin(Tick now) noexcept;
public:
    explicit MockWifi(LinkPolicy policy) noexcept;
    MockWifi(MockWifi const&)=delete;
    MockWifi& operator=(MockWifi const&)=delete;
    [[nodiscard]] LinkResult start(Tick now) noexcept;
    [[nodiscard]] LinkResult poll(Tick now) noexcept;
    [[nodiscard]] LinkResult event(LinkEvent event, Tick now) noexcept;
    void notify_loss() noexcept;
    void stop() noexcept;
    [[nodiscard]] LinkResult cleanup_complete(std::uint64_t attempt, Tick now) noexcept;
    // Scalar owner observations for serialized internal ingress decisions.
    // These do not publish a link token or establish observation freshness.
    [[nodiscard]] LinkPhase phase() const noexcept {return phase_;}
    [[nodiscard]] std::uint64_t attempt() const noexcept {return attempts_;}
    [[nodiscard]] bool cleanup_required() const noexcept {return cleanup_;}
    [[nodiscard]] LinkView view() const noexcept;
};
}
