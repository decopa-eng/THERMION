#pragma once
#include "thm/network_status_owner.hpp"
#ifdef ESP_PLATFORM
#include "esp_event.h"
#include "esp_netif.h"
#endif
namespace thm::qualification {
enum class StationEvent : std::uint8_t { associated, ipv4_ready, disconnected, ipv4_lost, stream_lost };
// Serialized event consumer. Caller owns ordered, loss-detecting delivery
// and one owner per boot; no polling-based inference of continuous Wi-Fi.
// Every association and IPv4 acquisition changes the corresponding
// logical generation. Loss/expiry requires a new association; overflow,
// missing/backward clock or event-stream loss permanently denies status.
class StationNetworkEvents final {
    candidate::NetworkStatusOwner owner_;
    std::optional<candidate::NetworkTick> last_{};
    std::uint64_t link_{},address_{},sequence_{};
    bool associated_{},terminal_{};
    [[nodiscard]] bool clock(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<candidate::NetworkStatus> current(std::optional<candidate::NetworkTick>) noexcept;
public:
    explicit StationNetworkEvents(candidate::NetworkTick maximum_age) noexcept:
        owner_(maximum_age),terminal_(!maximum_age){}
    StationNetworkEvents(StationNetworkEvents const&)=delete;
    StationNetworkEvents& operator=(StationNetworkEvents const&)=delete;
    [[nodiscard]] bool consume(StationEvent,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] candidate::NetworkStatusPort port() & noexcept;
    candidate::NetworkStatusPort port() &&=delete;
};
#ifdef ESP_PLATFORM
// Caller owns the station netif and dispatches actual SDK events in order
// on the SAME serialized owner context as all status readers. No event
// registration, Wi-Fi start, reconnect or credential/physical authority.
// A lost/overflowed dispatch queue must explicitly deliver stream_lost.
class SdkStationEvents final {
    StationNetworkEvents events_;
    esp_netif_t* const station_;
public:
    SdkStationEvents(esp_netif_t* station,candidate::NetworkTick maximum_age) noexcept:
        events_(maximum_age),station_(station){}
    [[nodiscard]] bool consume(esp_event_base_t,std::int32_t,void const*,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool stream_lost(std::optional<candidate::NetworkTick> now) noexcept {
        return events_.consume(StationEvent::stream_lost,now);
    }
    [[nodiscard]] candidate::NetworkStatusPort port() & noexcept{return events_.port();}
    candidate::NetworkStatusPort port() &&=delete;
};
#endif
}
