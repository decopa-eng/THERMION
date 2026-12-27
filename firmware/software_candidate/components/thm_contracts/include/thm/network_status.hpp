#pragma once
#include <cstdint>
#include <optional>
namespace thm::candidate {
using NetworkTick=std::uint64_t;
enum class LinkPhase : std::uint8_t { disconnected, associated, addressed };
struct NetworkIdentity {
    std::uint64_t link{},address{};
    constexpr bool operator==(NetworkIdentity const&) const noexcept=default;
};
struct NetworkEvent {
    NetworkIdentity identity{};
    std::uint64_t sequence{};
    NetworkTick observed_at{};
    LinkPhase phase{};
};
struct NetworkStatus {
    LinkPhase phase{};
    NetworkIdentity identity{};
    NetworkTick evaluated_at{},observed_at{};
};
struct NetworkStatusPort {
    void* context{};
    std::optional<NetworkStatus> (*read)(void*,std::optional<NetworkTick>) noexcept{};
    [[nodiscard]] std::optional<NetworkStatus> current(std::optional<NetworkTick> now) const noexcept {
        return context&&read?read(context,now):std::nullopt;
    }
};
// Identity is a fixture generation, not a credential or actual IP address.
[[nodiscard]] constexpr std::optional<NetworkIdentity> addressed_identity(
    std::optional<NetworkStatus> const& s,std::optional<NetworkTick> now) noexcept {
    if(!s||!now||s->evaluated_at!=*now||s->observed_at>*now||s->phase!=LinkPhase::addressed||
       !s->identity.link||!s->identity.address)return {};
    return s->identity;
}
}
