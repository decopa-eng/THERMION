#pragma once
#include "candidate_application.hpp"
#include "platform_clock.hpp"
#include "network_owner_notification.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Cooperative scheduling adapter for an already constructed, serialized
// root. No task creation, waits, auto-start, retries or provider ownership.
// The caller dispatches local commands separately, with local_stop()
// before a network turn whenever STOP is requested. Wake this loop on
// new work or external events. An unconsumed result
// must be handled in the same owner turn; it is never cached here.
enum class NetworkLoopState : std::uint8_t { invalid, waiting, serviced, clock_failed, input_lost, notification_invalid };
struct NetworkLoopResult {
    NetworkLoopState state{NetworkLoopState::invalid};
    std::optional<CandidateNetworkTurn> turn{};
    std::optional<candidate::NetworkTick> wake{};
};
struct NetworkOwnerEventResult {
    NetworkLoopResult network{};
    std::optional<thm::LocalStopStatus> stop{};
    std::optional<CandidateLocalDisplay> display{};
};
template<class Root> class NetworkOwnerLoop final {
    Root& root_;
    const candidate::NetworkTick active_,monitor_;
    std::optional<candidate::NetworkTick> last_{},wake_{};
    bool initialized_{},busy_{},failed_{},display_pending_{},input_lost_{},notification_invalid_{};
    void latch_clock_failure() noexcept {
        failed_=true;display_pending_=false;wake_.reset();root_.close();
    }
    [[nodiscard]] NetworkLoopResult clock_failed() noexcept {
        latch_clock_failure();
        return {NetworkLoopState::clock_failed,{},{}};
    }
public:
    NetworkOwnerLoop(Root& root,candidate::NetworkTick active,candidate::NetworkTick monitor) noexcept:
        root_(root),active_(active),monitor_(monitor){}
    NetworkOwnerLoop(NetworkOwnerLoop const&)=delete;
    NetworkOwnerLoop& operator=(NetworkOwnerLoop const&)=delete;
    // Local STOP has priority over the timer and even invalid cadence or
    // clock state. Do not poll providers, or return a cached wake/claim
    // from before STOP. Caller must dispatch again before sleeping.
    // Only the serialized owner can invoke this; no callback reentry.
    [[nodiscard]] thm::LocalStopStatus local_stop() noexcept {
        if(busy_||input_lost_||notification_invalid_)return thm::LocalStopStatus::unavailable;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        initialized_=false;display_pending_=false;wake_.reset();
        return root_.local_stop();
    }
    // Wait adapter discovered missing time after a waiting result.
    // Terminate rather than sleep on an untrustworthy time source.
    [[nodiscard]] NetworkLoopResult wait_clock_failed() noexcept {
        if(busy_)return {};
        if(input_lost_)return {NetworkLoopState::input_lost,{},{}};
        if(notification_invalid_)return {NetworkLoopState::notification_invalid,{},{}};
        if(failed_)return {NetworkLoopState::clock_failed,{},{}};
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        return clock_failed();
    }
    // Observe the additional clock sample used to compute a wait. A
    // regression between dispatch and wait is terminal too.
    [[nodiscard]] bool observe_wait_clock(std::optional<candidate::NetworkTick> now) noexcept {
        if(busy_||failed_||input_lost_||notification_invalid_)return false;
        if(!now||(last_&&*now<*last_)){(void)wait_clock_failed();return false;}
        last_=now;return true;
    }
    // Trusted input loss is terminal. Root::close() must assert logical STOP
    // before cleanup (both application roots do). No extra STOP invocation,
    // stale wake, provider poll, or presentation on this or later turns.
    // Ordinary priority STOP consumes its turn and discards coalesced presentation.
    // Due network work takes priority over display; a pending display is
    // serviced only on a waiting turn. Never combine a network claim
    // with a later dashboard read (that read can itself observe loss).
    // No display cache, extra polling cadence or provider start.
    [[nodiscard]] NetworkOwnerEventResult dispatch_notifications(std::uint32_t bits) noexcept {
        // One named event result on every path, eligible for NRVO.
        // Keep terminal, STOP and display results mutually exclusive.
        NetworkOwnerEventResult result{};
        if(busy_)return result;
        if(input_lost_){result.network.state=NetworkLoopState::input_lost;return result;}
        if(notification_invalid_){result.network.state=NetworkLoopState::notification_invalid;return result;}
        if(bits&owner_input_loss_bit){
            struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){b=true;}~Guard(){busy=false;}} guard(busy_);
            input_lost_=true;initialized_=false;display_pending_=false;wake_.reset();
            if(!failed_)root_.close();
            result.network.state=NetworkLoopState::input_lost;
            return result;
        }
        // The reserved slot is a typed local protocol. Unknown bits are
        // not a timeout or permission to drive known coalesced work.
        // Retire with logical STOP via close(), without a false STOP
        // receipt. Explicit input loss retains priority; a prior clock
        // fault has already closed the root and must not close it again.
        if(bits&~owner_notification_mask){
            if(failed_){result.network.state=NetworkLoopState::clock_failed;return result;}
            struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){b=true;}~Guard(){busy=false;}} guard(busy_);
            notification_invalid_=true;initialized_=false;display_pending_=false;wake_.reset();
            root_.close();
            result.network.state=NetworkLoopState::notification_invalid;
            return result;
        }
        if(bits&owner_stop_bit){result.stop=local_stop();return result;}
        if(bits&owner_display_bit)display_pending_=true;
        result.network=dispatch((bits&owner_work_bit)!=0);
        if(result.network.state==NetworkLoopState::clock_failed||result.network.state==NetworkLoopState::invalid)
            display_pending_=false;
        if(result.network.state!=NetworkLoopState::waiting||!display_pending_)return result;
        display_pending_=false;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){b=true;}~Guard(){busy=false;}} guard(busy_);
        result.display=root_.local_dashboard();
        if(result.display->wifi==WifiConnectionState::retired||result.display->wifi==WifiConnectionState::closed){
            initialized_=false;wake_.reset();result.network.wake.reset();
        }
        return result;
    }
    // signaled bypasses the wake only for an explicit owner event/new work.
    // Early timer dispatch is cheap: no root/provider read. Missing or
    // regressed platform time terminates this adapter and closes the root.
    [[nodiscard]] NetworkLoopResult dispatch(bool signaled=false) noexcept {
        // One named result, eligible for NRVO. A failed clock or missing
        // live wake must erase the provisional turn before closing.
        NetworkLoopResult result{};
        if(busy_)return result;
        if(input_lost_){result.state=NetworkLoopState::input_lost;return result;}
        if(notification_invalid_){result.state=NetworkLoopState::notification_invalid;return result;}
        if(!active_||active_>monitor_)return result;
        if(failed_){result.state=NetworkLoopState::clock_failed;return result;}
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){b=true;}~Guard(){busy=false;}} guard(busy_);
        const auto fail=[&]() noexcept {
            result.turn.reset();result.wake.reset();result.state=NetworkLoopState::clock_failed;
            latch_clock_failure();
        };
        const auto now=platform_monotonic_tick();
        if(!now||(last_&&*now<*last_)){fail();return result;}
        last_=now;
        if(initialized_&&!signaled&&(!wake_||*now<*wake_)){
            result.state=NetworkLoopState::waiting;result.wake=wake_;
            return result;
        }
        initialized_=true;
        result.turn=root_.poll_network_turn();
        const auto after=platform_monotonic_tick();
        if(!after||*after<*now){fail();return result;}
        last_=after;
        wake_=result.turn->next_wake(after,active_,monitor_);
        // No representable wake for a live lane is a scheduling fault,
        // not permission to leave resources alive indefinitely.
        if(!wake_&&(result.turn->wifi==WifiConnectionState::testing||
                   result.turn->wifi==WifiConnectionState::admitted)){fail();return result;}
        result.state=NetworkLoopState::serviced;result.wake=wake_;
        return result;
    }
};
}
#endif
