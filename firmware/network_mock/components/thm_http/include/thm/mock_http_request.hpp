#pragma once
#include "thm/http_request_mock_contracts.hpp"
#include <span>
namespace thm {
// Serialized, single live HTTP-session producer. Each invocation receives its
// current observation at the same logical tick. No cached/cross-instance input.
// No actual HTTP parser, socket, credential, allocator, or callback registration.
class MockHttpRequest final {
    RequestPolicy policy_;
    RequestPhase phase_{RequestPhase::idle};
    std::optional<Tick> now_{},deadline_{},session_deadline_{};
    // Engaged session_deadline_ denotes the current high-water scope.
    std::uint64_t highest_session_{},highest_link_{};
    std::uint32_t requests_{};
    std::optional<RequestIdentity> owned_{};
    static_assert(mock_response_capacity<=255U);
    std::optional<std::uint8_t> declared_{};
    std::array<std::uint8_t,mock_response_capacity> buffer_{};
    std::uint8_t received_{};
    std::optional<ApplicationVerdict> verdict_{};
    bool terminal_{};
    void retire(bool terminal=false) noexcept;
    bool refresh(HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] RequestResult correlate(RequestIdentity id,HttpSessionView const& session,Tick now) noexcept;
public:
    explicit MockHttpRequest(RequestPolicy p) noexcept;
    MockHttpRequest(MockHttpRequest const&)=delete;
    MockHttpRequest& operator=(MockHttpRequest const&)=delete;
    [[nodiscard]] RequestResult begin(HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] RequestResult response(RequestIdentity id,std::size_t size,HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] RequestResult append(RequestIdentity id,std::size_t offset,std::span<std::uint8_t const> bytes,HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] RequestResult complete(RequestIdentity id,HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] RequestResult decide(RequestIdentity id,ApplicationVerdict verdict,HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] std::optional<ResponseCopy> copy_response(RequestIdentity id,HttpSessionView const& session,Tick now) noexcept;
    [[nodiscard]] RequestView observe(HttpSessionView const& session,Tick now) noexcept;
    void cancel() noexcept;
    [[nodiscard]] RequestResult cleanup_complete(RequestIdentity id,HttpSessionView const& session,Tick now) noexcept;
};
}
