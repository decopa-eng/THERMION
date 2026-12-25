#pragma once
#include "thm/websocket_mock_contracts.hpp"
#include <span>
namespace thm {
// Serialized host-only witness. Frame inputs are already decoded synthetic
// units, NOT RFC wire frames; no actual HTTP upgrade, TLS, mask/RSV/UTF-8
// parser or close handshake. Control observations do not send anything.
class MockWebSocket final {
    WsPolicy policy_;
    WsPhase phase_{WsPhase::idle};
    std::optional<Tick> now_{},session_deadline_{},message_deadline_{};
    std::optional<std::uint64_t> link_{};
    std::uint64_t highest_link_{},frames_{};
    std::uint32_t sessions_{};
    std::optional<WsSessionId> owned_{};
    WsMessage body_{};
    bool partial_{},complete_{},terminal_{};
    void clear_body() noexcept;
    void retire(bool terminal=false) noexcept;
    bool refresh(std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] WsResult correlate(WsSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
public:
    explicit MockWebSocket(WsPolicy policy) noexcept;
    MockWebSocket(MockWebSocket const&)=delete;
    MockWebSocket& operator=(MockWebSocket const&)=delete;
    [[nodiscard]] WsResult begin(std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] WsResult step(WsSessionId id,WsStep step,std::uint32_t peer,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] WsResult frame(WsSessionId id,std::uint64_t sequence,WsKind kind,bool final,std::span<std::uint8_t const> bytes,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] std::optional<WsMessage> take(WsSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] WsView observe(std::optional<std::uint64_t> link,Tick now) noexcept;
    void cancel() noexcept;
    [[nodiscard]] WsResult cleanup_complete(WsSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
};
}
