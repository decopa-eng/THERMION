#pragma once
#include "thm/network_session.hpp"
#include "thm/mode_contracts.hpp"
namespace thm::candidate {
// Internal native envelope, not a public wire format or authentication protocol.
enum class ApiOperation : std::uint8_t { status=1, stop=2 };
struct ApiRequest {
    SessionToken token{};
    ApiOperation operation{};
    std::uint64_t mode_generation{};
    NetworkTick expiry{};
    constexpr bool operator==(ApiRequest const&) const noexcept=default;
};
inline constexpr std::size_t api_request_size=18;
[[nodiscard]] constexpr bool valid_api_request(ApiRequest const& r,std::optional<NetworkTick> now,NetworkTick maximum_ttl) noexcept {
    return now&&maximum_ttl&&supports(SessionConsumer::api,r.token.lane)&&r.token.network.link&&r.token.network.address&&
        r.token.session&&r.token.operation&&r.expiry>*now&&r.expiry-*now<=maximum_ttl&&
        ((r.operation==ApiOperation::status&&!r.mode_generation)||(r.operation==ApiOperation::stop&&r.mode_generation));
}
// Trusted, externally supplied per-request authentication and authorization.
// No caller-supplied role, bearer flag, or actual credential verification here.
struct ApiGrantPort {
    void* context{};
    bool (*check)(void*,ApiRequest const&,NetworkTick) noexcept{};
    [[nodiscard]] bool authorized(ApiRequest const& r,NetworkTick now) const noexcept {
        return context&&check&&check(context,r,now);
    }
};
struct ModeStatusSnapshot {
    thm::ModeView mode{};
    NetworkTick captured_at{};
};
struct ApiStatusPort {
    void* context{};
    std::optional<ModeStatusSnapshot> (*read)(void*,std::optional<NetworkTick>) noexcept{};
    [[nodiscard]] std::optional<ModeStatusSnapshot> current(std::optional<NetworkTick> now) const noexcept {
        return context&&read?read(context,now):std::nullopt;
    }
};
struct RemoteStopPort {
    void* context{};
    bool (*submit)(void*,ApiRequest const&,std::optional<NetworkTick>) noexcept{};
    [[nodiscard]] bool stop(ApiRequest const& r,std::optional<NetworkTick> now) const noexcept {
        return context&&submit&&submit(context,r,now);
    }
};
enum class ApiOutcome : std::uint8_t { refused, status_available, stop_applied_mock };
struct ApiReply {
    ApiOutcome outcome{ApiOutcome::refused};
    std::optional<ModeStatusSnapshot> status{};
};
}
