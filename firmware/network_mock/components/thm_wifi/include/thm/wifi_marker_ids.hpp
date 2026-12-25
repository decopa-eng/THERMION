#pragma once
#include <cstdint>
#include <limits>
namespace thm {
// One authority for a marker namespace. IDs are burned even if the
// subsequent SDK operation fails. No reset, copy or wrap. Serialize all
// reservations externally. The SDK uses one boot-lifetime authority.
template<std::int32_t Limit=std::numeric_limits<std::int32_t>::max()>
class WifiMarkerIds final {
    static_assert(Limit>0);
    std::int32_t issued_{};
public:
    constexpr WifiMarkerIds() noexcept=default;
    WifiMarkerIds(WifiMarkerIds const&)=delete;
    WifiMarkerIds& operator=(WifiMarkerIds const&)=delete;
    [[nodiscard]] constexpr std::int32_t reserve() noexcept {
        if(issued_==Limit)return 0;
        return ++issued_;
    }
};
}
