#pragma once
#include "thm/snapmaker_status_observation.hpp"
namespace thm::candidate {
// Legacy Snapmaker 2.0 only. This is a sensitive request target, not a URL
// for logging or persistence. Token possession does not prove printer identity.
// No connect/disconnect, credentials discovery, or command endpoint.
struct SnapmakerStatusRequest {
    static constexpr std::size_t capacity=64;
    std::array<char,capacity> bytes{};
    std::size_t size{};
    [[nodiscard]] std::string_view target() const & noexcept{
        return size<=bytes.size()?std::string_view(bytes.data(),size):std::string_view{};
    }
    std::string_view target() const &&=delete;
    static constexpr std::uint16_t port=8080;
};
[[nodiscard]] std::optional<SnapmakerStatusRequest> make_snapmaker_status_request(
    SnapmakerProfile,std::string_view confirmed_token) noexcept;
}
