#pragma once
#include "thm/network_status_owner.hpp"
#include <array>
#ifdef ESP_PLATFORM
#include "esp_event.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#else
#include <mutex>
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
// Bounded single-producer/single-consumer handoff. Only the consumer
// touches the state machine; the event producer copies timestamped values.
// No queue allocation or SDK payload retained. Overflow is sticky.
// A short task-context critical section protects queue storage on ESP;
// the native qualification uses a mutex. State transitions and provider
// calls always execute outside the queue guard. Both contexts must be
// quiescent before destruction; one serialized reader, not an ISR API.
class StationEventQueue final {
    struct Entry {StationEvent event{};candidate::NetworkTick tick{};};
    static constexpr unsigned slots=9;
    StationNetworkEvents events_;
    std::array<Entry,slots> queue_{};
    unsigned head_{},tail_{};
    bool lost_{};
#ifdef ESP_PLATFORM
    portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
#else
    std::mutex mux_{};
#endif
    struct Guard {
        StationEventQueue& owner;
        explicit Guard(StationEventQueue& q) noexcept:owner(q){
#ifdef ESP_PLATFORM
            taskENTER_CRITICAL(&owner.mux_);
#else
            owner.mux_.lock();
#endif
        }
        ~Guard(){
#ifdef ESP_PLATFORM
            taskEXIT_CRITICAL(&owner.mux_);
#else
            owner.mux_.unlock();
#endif
        }
        Guard(Guard const&)=delete;
        Guard& operator=(Guard const&)=delete;
    };
    [[nodiscard]] std::optional<candidate::NetworkStatus> current(std::optional<candidate::NetworkTick>) noexcept;
public:
    explicit StationEventQueue(candidate::NetworkTick maximum_age) noexcept:events_(maximum_age){}
    StationEventQueue(StationEventQueue const&)=delete;
    StationEventQueue& operator=(StationEventQueue const&)=delete;
    // True means queued, not that the event established network authority.
    [[nodiscard]] bool enqueue(StationEvent,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] candidate::NetworkStatusPort port() & noexcept;
    candidate::NetworkStatusPort port() &&=delete;
};
#ifdef ESP_PLATFORM
// Caller owns the station netif and handler registration/unregistration.
// Use one SDK event-loop producer and one serialized reader; the callback
// copies only normalized event/tick, never a borrowed payload. Upstream
// event loss must explicitly deliver stream_lost. No Wi-Fi start/reconnect.
class SdkStationEvents final {
    StationEventQueue events_;
    esp_netif_t* const station_;
public:
    SdkStationEvents(esp_netif_t* station,candidate::NetworkTick maximum_age) noexcept:
        events_(maximum_age),station_(station){}
    [[nodiscard]] bool consume(esp_event_base_t,std::int32_t,void const*,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool stream_lost(std::optional<candidate::NetworkTick> now) noexcept {
        return events_.enqueue(StationEvent::stream_lost,now);
    }
    static void dispatch(void*,esp_event_base_t,std::int32_t,void*) noexcept;
    [[nodiscard]] candidate::NetworkStatusPort port() & noexcept{return events_.port();}
    candidate::NetworkStatusPort port() &&=delete;
};
#endif
}
