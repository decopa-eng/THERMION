#pragma once
#include "thm/auth_mock_contracts.hpp"
namespace thm {
// Serialized single-provider observations; no credentials or actual identity
// verification. Caller must supply fresh readiness/identity observations.
class MockAuth final {
    AuthPolicy policy_;
    struct Lane {
        std::uint64_t highest_session{}, highest_link{}, sequence{};
        std::optional<AuthBinding> active{};
        std::optional<Tick> observed_deadline{};
    };
    std::array<Lane,3> lanes_{};
    std::optional<Tick> now_{};
    bool fault_{};
    static std::optional<std::size_t> index(TrustTransport) noexcept;
    bool time(Tick now) noexcept;
    void clear(Lane& lane) noexcept;
    bool live(Lane& lane,std::optional<AuthObservation> obs,Tick now) noexcept;
public:
    explicit MockAuth(AuthPolicy policy) noexcept;
    MockAuth(MockAuth const&)=delete;
    MockAuth& operator=(MockAuth const&)=delete;
    [[nodiscard]] std::optional<AuthBinding> bind(AuthObservation obs,std::uint32_t principal,bool identity_verified,Tick now) noexcept;
    [[nodiscard]] AuthDecision authorize(AuthRequest const& request,std::optional<AuthObservation> obs,Tick now) noexcept;
    void revoke(TrustScope scope,Tick now) noexcept;
    void revoke_all() noexcept;
    [[nodiscard]] bool observe(TrustTransport transport,std::optional<AuthObservation> obs,Tick now) noexcept;
    [[nodiscard]] AuthPort port() noexcept;
};
}
