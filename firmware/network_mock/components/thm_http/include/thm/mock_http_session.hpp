#pragma once
#include "thm/http_session_mock_contracts.hpp"
namespace thm {
// Serialized host fixture. The composition owner must supply the current
// link token from one live link owner at every boundary, never cached views.
// One synthetic resource; no socket, TLS, credential or request authority.
class MockHttpSession final {
    HttpSessionPolicy policy_;
    HttpPhase phase_{HttpPhase::idle};
    std::optional<Tick> last_now_{}, deadline_{};
    std::optional<std::uint64_t> current_link_{};
    std::uint64_t highest_link_{};
    std::uint32_t sessions_{};
    std::optional<HttpSessionIdentity> owned_{};
    std::optional<HttpEvent> last_event_{};
    bool terminal_{};
    void retire(bool terminal=false) noexcept;
    bool time(Tick now) noexcept;
    bool refresh(std::optional<std::uint64_t> link,Tick now) noexcept;
public:
    explicit MockHttpSession(HttpSessionPolicy policy) noexcept;
    MockHttpSession(MockHttpSession const&)=delete;
    MockHttpSession& operator=(MockHttpSession const&)=delete;
    [[nodiscard]] HttpResult begin(std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] HttpResult event(HttpEvent e,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] HttpSessionView observe(std::optional<std::uint64_t> link,Tick now) noexcept;
    void cancel() noexcept;
    [[nodiscard]] HttpResult cleanup_complete(HttpSessionIdentity id,std::optional<std::uint64_t> link,Tick now) noexcept;
};
}
