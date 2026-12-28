#pragma once
#include "candidate_application.hpp"
#include "platform_clock.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Cooperative scheduling adapter for an already constructed, serialized
// root. No task creation, waits, auto-start, retries or provider ownership.
// The caller dispatches local commands separately, with local_stop()
// before a network turn whenever STOP is requested. Wake this loop on
// new work or external events. An unconsumed result
// must be handled in the same owner turn; it is never cached here.
enum class NetworkLoopState : std::uint8_t { invalid, waiting, serviced, clock_failed };
struct NetworkLoopResult {
    NetworkLoopState state{NetworkLoopState::invalid};
    std::optional<CandidateNetworkTurn> turn{};
    std::optional<candidate::NetworkTick> wake{};
};
template<class Root> class NetworkOwnerLoop final {
    Root& root_;
    const candidate::NetworkTick active_,monitor_;
    std::optional<candidate::NetworkTick> last_{},wake_{};
    bool initialized_{},busy_{},failed_{};
    [[nodiscard]] NetworkLoopResult clock_failed() noexcept {
        failed_=true;wake_.reset();root_.close();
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
        if(busy_)return thm::LocalStopStatus::unavailable;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        initialized_=false;wake_.reset();
        return root_.local_stop();
    }
    // signaled bypasses the wake only for an explicit owner event/new work.
    // Early timer dispatch is cheap: no root/provider read. Missing or
    // regressed platform time terminates this adapter and closes the root.
    [[nodiscard]] NetworkLoopResult dispatch(bool signaled=false) noexcept {
        if(busy_||!active_||active_>monitor_)return {};
        if(failed_)return {NetworkLoopState::clock_failed,{},{}};
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        const auto now=platform_monotonic_tick();
        if(!now||(last_&&*now<*last_))return clock_failed();
        last_=now;
        if(initialized_&&!signaled&&(!wake_||*now<*wake_))
            return {NetworkLoopState::waiting,{},wake_};
        initialized_=true;
        auto turn=root_.poll_network_turn();
        const auto after=platform_monotonic_tick();
        if(!after||*after<*now)return clock_failed();
        last_=after;
        wake_=turn.next_wake(after,active_,monitor_);
        // No representable wake for a live lane is a scheduling fault,
        // not permission to leave resources alive indefinitely.
        if(!wake_&&(turn.wifi==WifiConnectionState::testing||
                   turn.wifi==WifiConnectionState::admitted))return clock_failed();
        return {NetworkLoopState::serviced,turn,wake_};
    }
};
}
#endif
