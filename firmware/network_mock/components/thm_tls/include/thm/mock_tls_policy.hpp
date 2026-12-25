#pragma once
#include "thm/tls_mock_contracts.hpp"
namespace thm {
// Fixed three-lane synthetic challenge owner. One serialized live link
// producer; scope session IDs increase within each transport owner.
// No certificates, TLS implementation, sockets or production trust decision.
class MockTlsPolicy final {
    TrustPolicy policy_;
    struct Lane {
        std::uint64_t highest_session{};
        std::optional<TrustChallenge> pending{};
    };
    std::array<Lane,3> lanes_{};
    std::optional<Tick> now_{};
    std::optional<std::uint64_t> link_{};
    std::uint64_t highest_link_{},nonce_{};
    bool fault_{};
    static std::optional<std::size_t> index(TrustTransport transport) noexcept;
    void clear_pending() noexcept;
    bool refresh(std::optional<std::uint64_t> link,Tick now) noexcept;
public:
    explicit MockTlsPolicy(TrustPolicy policy) noexcept;
    MockTlsPolicy(MockTlsPolicy const&)=delete;
    MockTlsPolicy& operator=(MockTlsPolicy const&)=delete;
    [[nodiscard]] std::optional<TrustChallenge> begin(TrustScope scope,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] TrustDecision evaluate(TrustEvidence const& evidence,std::optional<std::uint64_t> link,Tick now) noexcept;
    void cancel(TrustScope scope,std::optional<std::uint64_t> link,Tick now) noexcept;
    void revoke_all() noexcept;
};
}
