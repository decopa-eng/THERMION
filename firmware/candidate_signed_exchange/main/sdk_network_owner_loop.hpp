#pragma once
#include "network_owner_loop.hpp"
#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
namespace thm::qualification {
// Caller reserves notification slot 0 for these bits. Both the station
// producer and local STOP producer must keep this task alive; STOP is
// explicitly submitted by the local input path, never by a network peer.
// Task-context API, no physical STOP latency or actuator authority.
[[nodiscard]] inline bool signal_owner_stop(TaskHandle_t task) noexcept {
    return task&&xTaskNotify(task,owner_stop_bit,eSetBits)==pdPASS;
}
// Explicit local presentation request; no remote command authority.
[[nodiscard]] inline bool signal_owner_display(TaskHandle_t task) noexcept {
    return task&&xTaskNotify(task,owner_display_bit,eSetBits)==pdPASS;
}
// Only trusted local task-context producers may signal stream loss. A
// successful post means queued notification, not physical STOP delivery.
[[nodiscard]] inline bool signal_owner_input_loss(TaskHandle_t task) noexcept {
    return task&&xTaskNotify(task,owner_input_loss_bit,eSetBits)==pdPASS;
}
template<class Owner> class SelectedRuntimeOwnerSession;
template<class Root> class SdkNetworkOwnerLoop final {
    NetworkOwnerLoop<Root> loop_;
    TaskHandle_t const task_;
    bool selected_revoked_{},selected_callback_{};
    // Only the serialized selected session can permanently revoke its
    // private SDK adapter. Revoke the grant without taking a notification,
    // constructing a STOP receipt, closing a provider or implying loss.
    template<class Owner> friend class SelectedRuntimeOwnerSession;
    [[nodiscard]] bool revoke_selected_session(Root const& root) noexcept {
        if(!task_||task_!=xTaskGetCurrentTaskHandle()||!loop_.owns(root)||selected_callback_||!loop_.dispatch_available())
            return false;
        selected_revoked_=true;loop_.discard_local_read();return true;
    }
    // Selected post/presentation callbacks execute outside the lower
    // dispatch guard. The same bound task may post a real notification,
    // but may not recursively access this adapter until the callback
    // returns. Private session-only entry; no task or notification taken.
    template<class Callback>
    [[nodiscard]] bool selected_external_callback(Root const& root,Callback&& callback) noexcept {
        if(!dispatch_available(root))return false;
        struct Guard {
            bool& active;
            explicit Guard(bool& flag) noexcept:active(flag){active=true;}
            ~Guard(){active=false;}
        } guard(selected_callback_);
        return callback();
    }
    [[nodiscard]] static std::uint32_t take(TickType_t ticks) noexcept {
        std::uint32_t bits{};
        if(xTaskNotifyWait(0,UINT32_MAX,&bits,ticks)!=pdTRUE)return 0;
        // A delivered empty notification is malformed, not a timeout.
        // Forward only reserved/unknown bits to the existing retirement path.
        return bits?bits:~owner_notification_mask;
    }
public:
    SdkNetworkOwnerLoop(Root& root,TaskHandle_t task,candidate::NetworkTick active,
        candidate::NetworkTick monitor) noexcept:loop_(root,active,monitor),task_(task){}
    SdkNetworkOwnerLoop(SdkNetworkOwnerLoop const&)=delete;
    SdkNetworkOwnerLoop& operator=(SdkNetworkOwnerLoop const&)=delete;
    // Compare immutable binding and actual caller task before any root,
    // worker, or preview access. This is local task identity, not peer auth.
    [[nodiscard]] bool owns_current(Root const& root) const noexcept {
        return task_&&task_==xTaskGetCurrentTaskHandle()&&loop_.owns(root)&&!selected_revoked_&&!selected_callback_;
    }
    // Co-owned lanes must check this before entering their own handler,
    // not after a refused reentrant dispatch.
    [[nodiscard]] bool dispatch_available(Root const& root) const noexcept {
        return owns_current(root)&&loop_.dispatch_available();
    }
    // Same task and root as the actual notification dispatcher. No
    // status read from a foreign task, no extra wake or notification take.
    template<class Consume>
    [[nodiscard]] bool consume_local_read(Root const& root,std::uint64_t id,Consume&& consume) noexcept {
        return owns_current(root)&&loop_.consume_local_read(root,id,static_cast<Consume&&>(consume));
    }
    // Only the bound serialized task may stage or post a read. Failed
    // notification delivery destroys the request; never retry implicitly.
    [[nodiscard]] bool request_local_read(Root const& root,std::uint64_t id) noexcept {
        if(!owns_current(root)||!loop_.stage_local_read(root,id))return false;
        if(xTaskNotify(task_,owner_status_read_bit,eSetBits)==pdPASS)return true;
        loop_.discard_local_read();return false;
    }
    // A request refused by the co-owned lane must not become acceptable
    // after it retires. Burn the identity without posting or waking.
    void reject_local_read(Root const& root,std::uint64_t id) noexcept {
        if(!dispatch_available(root))return;
        (void)loop_.stage_local_read(root,id);loop_.discard_local_read();
    }
    // Other co-owned lanes consume the quiet owner turn even if they
    // cannot publish. Foreign tasks/roots may not invalidate the grant.
    void discard_local_read(Root const& root) noexcept {
        if(dispatch_available(root))loop_.discard_local_read();
    }
    // Boot and qualification must not block waiting for a missing event.
    [[nodiscard]] NetworkOwnerEventResult try_advance() noexcept {
        if(!task_||task_!=xTaskGetCurrentTaskHandle()||selected_revoked_||selected_callback_||!loop_.dispatch_available())return {};
        // In particular, a reentrant sink cannot consume a queued STOP.
        return loop_.dispatch_notifications(take(0));
    }
    // One bounded owner turn, with at most one notification wait.
    // May sleep indefinitely ONLY if no live lane supplies a wake.
    // A producer arriving between the check and wait sets persistent
    // bits; xTaskNotifyWait clears on exit, not entry.
    [[nodiscard]] NetworkOwnerEventResult advance() noexcept {
        // Keep one named return object across all paths (eligible for
        // NRVO). try_advance already checks the task and returns invalid
        // on mismatch; an invalid result never enters the wait branch.
        auto result=try_advance();
        if(result.network.state!=NetworkLoopState::waiting||result.stop||result.display||loop_.local_read_granted())return result;
        loop_.discard_local_read();
        TickType_t timeout=portMAX_DELAY;
        if(result.network.wake){
            const auto now=platform_monotonic_tick();
            if(!loop_.observe_wait_clock(now)||!now){
                // Waiting had neither STOP nor display. Replace only the
                // network result; no prior wake or turn may escape.
                loop_.wait_clock_failed_into(result.network);
                return result;
            }
            // Linux uses 64-bit ticks; ESP32-C3 uses 32-bit ticks.
            // Bound in the wide domain before narrowing to the converter.
            static_assert(sizeof(TickType_t)<=sizeof(std::uint64_t));
            constexpr auto cap=owner_finite_tick_cap(static_cast<std::uint64_t>(portMAX_DELAY));
            static_assert(cap>0&&configTICK_RATE_HZ>0);
            timeout=static_cast<TickType_t>(owner_wait_ticks(*now,*result.network.wake,
                static_cast<std::uint32_t>(configTICK_RATE_HZ),cap));
        }
        loop_.dispatch_notifications_into(take(timeout),result);
        return result;
    }
    // A trusted co-owned local lane supplies an absolute monotonic wake.
    // The existing unbounded/target path remains unchanged. No producer
    // bit is synthesized: an actual queued notification still wins.
    [[nodiscard]] NetworkOwnerEventResult advance_until(candidate::NetworkTick upper) noexcept {
        return advance_until(upper,[]() noexcept {return false;});
    }
    // A serialized local lane may supply a pure non-consuming readiness
    // predicate. Check only after owner priority and clock validation,
    // immediately before the wait. Even ready means poll the real owner
    // notification slot again, not dispatch invented work. A result
    // published after the hint can still incur the existing finite wait.
    template<class Ready>
    [[nodiscard]] NetworkOwnerEventResult advance_until(candidate::NetworkTick upper,Ready&& ready) noexcept {
        auto result=try_advance();
        if(result.network.state!=NetworkLoopState::waiting||result.stop||result.display||loop_.local_read_granted())return result;
        const auto now=platform_monotonic_tick();
        if(!loop_.observe_wait_clock(now)||!now){
            loop_.wait_clock_failed_into(result.network);
            return result;
        }
        if(result.network.wake&&*result.network.wake<upper)upper=*result.network.wake;
        static_assert(sizeof(TickType_t)<=sizeof(std::uint64_t));
        constexpr auto cap=owner_finite_tick_cap(static_cast<std::uint64_t>(portMAX_DELAY));
        static_assert(cap>0&&configTICK_RATE_HZ>0);
        const auto timeout=static_cast<TickType_t>(owner_wait_ticks(*now,upper,
            static_cast<std::uint32_t>(configTICK_RATE_HZ),cap));
        loop_.dispatch_notifications_into(take(ready()?TickType_t{0}:timeout),result);
        return result;
    }
};
}
#endif
