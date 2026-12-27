#pragma once
#include "thm/network_status.hpp"
#include <array>
#include <span>
namespace thm::candidate {
enum class TransportLane : std::uint8_t { http, mqtt, websocket };
enum class SessionResult : std::uint8_t { refused, accepted, complete, retired, notified, notification_failed };
struct SessionToken {
    TransportLane lane{};
    NetworkIdentity network{};
    std::uint64_t session{},operation{};
    constexpr bool operator==(SessionToken const&) const noexcept=default;
};
inline constexpr std::size_t session_capacity=256;
struct SessionPayload {
    SessionToken token{};
    std::size_t size{};
    std::array<std::uint8_t,session_capacity> bytes{};
};
struct SessionReadPort {
    void* context{};
    std::optional<SessionPayload> (*take)(void*,SessionToken,std::optional<NetworkTick>) noexcept{};
    [[nodiscard]] std::optional<SessionPayload> read(SessionToken t,std::optional<NetworkTick> now) const noexcept {
        return context&&take?take(context,t,now):std::nullopt;
    }
};
// Structural assembly only. Consumers must validate protocol and content.
enum class SessionConsumer : std::uint8_t { api,bambu,klipper,snapmaker,prusa };
[[nodiscard]] constexpr bool supports(SessionConsumer c,TransportLane l) noexcept {
    switch(l){
    case TransportLane::http:return c==SessionConsumer::api||c==SessionConsumer::bambu||c==SessionConsumer::klipper||c==SessionConsumer::snapmaker||c==SessionConsumer::prusa;
    case TransportLane::mqtt:return c==SessionConsumer::api||c==SessionConsumer::bambu;
    case TransportLane::websocket:return c==SessionConsumer::api||c==SessionConsumer::klipper||c==SessionConsumer::snapmaker;
    }
    return false;
}
class NetworkSessionReader final {
    SessionConsumer role_;
    TransportLane lane_;
    SessionReadPort port_;
public:
    NetworkSessionReader(SessionConsumer r,TransportLane l,SessionReadPort p) noexcept:role_(r),lane_(l),port_(p){}
    [[nodiscard]] std::optional<SessionPayload> read(SessionToken t,std::optional<NetworkTick> now) const noexcept {
        if(t.lane!=lane_||!supports(role_,lane_))return {};
        auto p=port_.read(t,now);
        if(!p||p->token!=t||!p->size||p->size>p->bytes.size())return {};
        return p;
    }
};
}
