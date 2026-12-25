#pragma once
#include "thm/network_mock_contracts.hpp"
#include <array>
#include <cstddef>
namespace thm {
inline constexpr std::uint32_t websocket_mock_revision=1;
inline constexpr std::size_t ws_mock_capacity=32, ws_mock_control_capacity=125;
enum class WsPhase : std::uint8_t { idle, connecting, connected, peer_verified, ready, retiring, faulted };
enum class WsStep : std::uint8_t { connected, peer_verified, ready };
enum class WsKind : std::uint8_t { binary, continuation, ping, pong, close, text };
enum class WsResult : std::uint8_t { accepted, ignored, rejected, retired, unavailable, control_observed };
struct WsPolicy {
    Tick session_lifetime{}, message_lifetime{};
    std::uint32_t maximum_sessions{}, maximum_frames{}, expected_peer{};
};
struct WsSessionId {
    std::uint64_t link{}, generation{};
    constexpr bool operator==(WsSessionId const&) const noexcept=default;
};
struct WsMessageId {
    WsSessionId session{};
    std::uint64_t first_frame{};
    constexpr bool operator==(WsMessageId const&) const noexcept=default;
};
struct WsMessage {
    WsMessageId id{};
    std::array<std::uint8_t,ws_mock_capacity> bytes{};
    std::size_t size{};
};
struct WsView {
    WsPhase phase{WsPhase::idle};
    std::optional<WsSessionId> session{};
    std::optional<Tick> session_deadline{}, message_deadline{};
    bool cleanup_required{}, partial{}, complete{};
    std::size_t received{};
    std::uint64_t frames_received{};
};
}
