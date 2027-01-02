#pragma once
#include "thm/network_status_owner.hpp"
#include "thm/wifi_setup.hpp"
#include "network_owner_notification.hpp"
#include <array>
#include <span>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "esp_event.h"
#include "esp_netif.h"
#else
#include <mutex>
#endif
#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif
namespace thm::qualification {
enum class StationEvent : std::uint8_t { associated, ipv4_ready, disconnected, ipv4_lost, stream_lost, started };
enum class StationStartEvidence : std::uint8_t { unavailable, fresh, observed };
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
// Optional nonblocking owner notification. The producer signals AFTER
// releasing the queue guard, including terminal loss/refusal. It carries
// no status, command or authority. The receiver must retain/coalesce the
// signal until the serialized owner consumes it; never call the root or
// queue from the callback. Context outlives all registered producers.
struct StationOwnerWake {
    void* context{};
    void (*signal)(void*) noexcept{};
    [[nodiscard]] constexpr bool valid() const noexcept {
        return static_cast<bool>(context)==static_cast<bool>(signal);
    }
    void notify() const noexcept {if(context&&signal)signal(context);}
};
#ifdef ESP_PLATFORM
// Dedicated task notification slot 0; the owner must reserve it and keep
// the task alive until producers are detached and proven quiescent.
// Task-context producer only, not an ISR or a task creation API.
[[nodiscard]] inline StationOwnerWake station_task_wake(TaskHandle_t task) noexcept {
    if(!task)return {};
    return {task,[](void* p) noexcept {
        (void)xTaskNotify(static_cast<TaskHandle_t>(p),owner_work_bit,eSetBits);
    }};
}
#endif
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
    bool lost_{},pretrial_activity_{},start_seen_{};
    const StationOwnerWake wake_;
    std::optional<candidate::NetworkTick> last_enqueued_{},last_read_{};
    std::optional<candidate::NetworkTick> start_tick_{};
    std::optional<candidate::WifiSetupRequest> trial_{};
    std::array<std::uint8_t,32> trial_ssid_{};
    std::size_t trial_ssid_size_{};
    candidate::NetworkTick trial_start_{},trial_ip_{};
    bool trial_associated_{},trial_addressed_{};
    std::optional<candidate::NetworkStatus> snapshot_{};
    void retire_locked() noexcept;
    [[nodiscard]] bool enqueue_checked(StationEvent,std::optional<candidate::NetworkTick>,
        std::span<std::uint8_t const>) noexcept;
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
#else
    std::mutex mux_{};
#endif
    struct Guard {
        StationEventQueue& owner;
        explicit Guard(StationEventQueue& q) noexcept:owner(q){
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
            taskENTER_CRITICAL(&owner.mux_);
#else
            owner.mux_.lock();
#endif
        }
        ~Guard(){
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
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
    explicit StationEventQueue(candidate::NetworkTick maximum_age,StationOwnerWake wake={}) noexcept:
        events_(maximum_age),lost_(!maximum_age||!wake.valid()),wake_(wake){}
    [[nodiscard]] bool wake_valid() const noexcept{return wake_.valid();}
    // Sticky terminal loss only; queue silence or pending association is not loss.
    [[nodiscard]] bool retired() noexcept {Guard guard(*this);return lost_;}
    StationEventQueue(StationEventQueue const&)=delete;
    StationEventQueue& operator=(StationEventQueue const&)=delete;
    // True means queued, not that the event established network authority.
    [[nodiscard]] bool enqueue(StationEvent,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool enqueue_association(std::span<std::uint8_t const> ssid,
        std::optional<candidate::NetworkTick>) noexcept;
    // Arm only under independently established exclusive first-connect
    // ownership and old-producer quiescence. Queue silence alone is NOT
    // a producer fence. No SDK command or attempt identity is inferred.
    // No prior association, IP, loss, or repeated start may be hidden by
    // draining/expiry. A fresh-start witness is historical, not a fence.
    [[nodiscard]] std::optional<candidate::NetworkTick> first_start() noexcept;
    [[nodiscard]] StationStartEvidence start_evidence() noexcept;
    [[nodiscard]] bool arm_trial(candidate::WifiSetupRequest const&,std::span<std::uint8_t const> ssid,
        candidate::NetworkTick start) noexcept;
    // Historical snapshot of the SAME consumed network event; no clock
    // advancement, no draining, no new identity generated here.
    [[nodiscard]] std::optional<candidate::WifiTrialEvidence> trial_evidence() noexcept;
    [[nodiscard]] candidate::NetworkStatusPort port() & noexcept;
    candidate::NetworkStatusPort port() &&=delete;
};
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
// Caller owns an existing default event loop and station netif. Register
// before station activity, from the serialized owner task (not a callback).
// Keep both alive until successful detach and confirmed callback quiescence.
// No automatic loop creation, Wi-Fi start or reconnect. Upstream event
// loss must still be explicitly reported. The single wildcard subscription
// avoids partial registration; unrelated events are filtered immediately.
class SdkStationEvents final {
    StationEventQueue events_;
    esp_netif_t* const station_;
    esp_event_handler_instance_t instance_{};
    // Lifecycle and port reads share the serialized owner context.
    // The SDK event task only touches the guarded queue.
    bool attempted_{},attached_{};
    [[nodiscard]] std::optional<candidate::NetworkStatus> current(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool consume(esp_event_base_t,std::int32_t,void const*,
        std::optional<candidate::NetworkTick>) noexcept;
    static void dispatch(void*,esp_event_base_t,std::int32_t,void*) noexcept;
public:
    SdkStationEvents(esp_netif_t* station,candidate::NetworkTick maximum_age,StationOwnerWake wake={}) noexcept:
        events_(maximum_age,wake),station_(station){}
    // One-shot subscription. Detach invalidates status even if SDK removal
    // fails; retain this object and retry removal in that case. No implicit
    // destructor unregister or reboot: caller must not destroy while the
    // handler is registered or a callback/consumer can still access it.
    [[nodiscard]] bool attach_default() noexcept;
    [[nodiscard]] bool detach_default() noexcept;
    [[nodiscard]] bool registered() const noexcept{return instance_!=nullptr;}
    [[nodiscard]] bool attached() const noexcept{return attached_&&instance_!=nullptr;}
    [[nodiscard]] std::optional<candidate::NetworkTick> first_start() noexcept;
    [[nodiscard]] StationStartEvidence start_evidence() noexcept;
    [[nodiscard]] bool arm_trial(candidate::WifiSetupRequest const&,std::span<std::uint8_t const>,
        candidate::NetworkTick) noexcept;
    [[nodiscard]] std::optional<candidate::WifiTrialEvidence> trial_evidence() noexcept;
    [[nodiscard]] bool stream_lost(std::optional<candidate::NetworkTick> now) noexcept {
        return events_.enqueue(StationEvent::stream_lost,now);
    }
    // The SDK port cannot expose queued authority before successful
    // registration or after detach starts, including failed unregister.
    [[nodiscard]] candidate::NetworkStatusPort port() & noexcept;
    candidate::NetworkStatusPort port() &&=delete;
};
#endif
}
