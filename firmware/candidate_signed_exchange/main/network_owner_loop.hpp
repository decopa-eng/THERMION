#pragma once
#include "candidate_application.hpp"
#include "platform_clock.hpp"
#include "network_owner_notification.hpp"
#include <new>
#include <type_traits>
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
    std::uint64_t last_read_id_{},pending_read_id_{},granted_read_id_{};
    void retire_clock() noexcept {
        failed_=true;display_pending_=false;discard_local_read();wake_.reset();root_.close();
    }
    [[nodiscard]] NetworkLoopResult clock_failed() noexcept {
        retire_clock();
        return {NetworkLoopState::clock_failed,{},{}};
    }
    // The wait path needs only a terminal state, not a discarded full
    // observation. Retire exactly once and preserve terminal precedence.
    [[nodiscard]] NetworkLoopState wait_failure_state() noexcept {
        discard_local_read();
        if(busy_)return NetworkLoopState::invalid;
        if(input_lost_)return NetworkLoopState::input_lost;
        if(notification_invalid_)return NetworkLoopState::notification_invalid;
        if(failed_)return NetworkLoopState::clock_failed;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        retire_clock();
        return NetworkLoopState::clock_failed;
    }
public:
    NetworkOwnerLoop(Root& root,candidate::NetworkTick active,candidate::NetworkTick monitor) noexcept:
        root_(root),active_(active),monitor_(monitor){}
    [[nodiscard]] bool owns(Root const& root) const noexcept {return &root_==&root;}
    // One serialized owner-local request slot, not a remote credential.
    // Any new attempt from the bound root destroys previous pending/granted
    // work; identifiers are nonzero and strictly increasing for this loop's
    // lifetime. Skips are allowed, reuse/wrap is not. No allocation or queue.
    [[nodiscard]] bool stage_local_read(Root const& root,std::uint64_t id) noexcept {
        if(!owns(root)||busy_)return false;
        discard_local_read();
        if(!id||id<=last_read_id_||failed_||input_lost_||notification_invalid_)return false;
        last_read_id_=id;pending_read_id_=id;return true;
    }
    // The trusted synchronous consumer runs under the same non-reentrant
    // owner guard as dispatch. Burn before invoking it; even a failed sink
    // cannot retry or expose a grant on a later turn.
    template<class Consume>
    [[nodiscard]] bool consume_local_read(Root const& root,std::uint64_t id,Consume&& consume) noexcept {
        if(!owns(root)||busy_)return false;
        const bool ready=id&&id==granted_read_id_&&initialized_&&!failed_&&!input_lost_&&
            !notification_invalid_&&!display_pending_&&!wake_;
        discard_local_read();
        if(!ready)return false;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        consume();return true;
    }
    [[nodiscard]] bool dispatch_available() const noexcept{return !busy_;}
    void discard_local_read() noexcept {pending_read_id_=0;granted_read_id_=0;}
    [[nodiscard]] bool local_read_granted() const noexcept{return granted_read_id_!=0;}
    NetworkOwnerLoop(NetworkOwnerLoop const&)=delete;
    NetworkOwnerLoop& operator=(NetworkOwnerLoop const&)=delete;
    // Local STOP has priority over the timer and even invalid cadence or
    // an unchecked clock. Once clock failure has closed the root, refuse
    // further STOP calls. Do not poll providers or return a cached wake/claim
    // from before STOP. Caller must dispatch again before sleeping.
    // Only the serialized owner can invoke this; no callback reentry.
    [[nodiscard]] thm::LocalStopStatus local_stop() noexcept {
        if(busy_||failed_||input_lost_||notification_invalid_)return thm::LocalStopStatus::unavailable;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){busy=true;}~Guard(){busy=false;}} guard(busy_);
        initialized_=false;display_pending_=false;discard_local_read();wake_.reset();
        return root_.local_stop();
    }
    // Wait adapter discovered missing time after a waiting result.
    // Terminate rather than sleep on an untrustworthy time source.
    [[nodiscard]] NetworkLoopResult wait_clock_failed() noexcept {
        return {wait_failure_state(),{},{}};
    }
    // Only the network observation is owned here. A waiting SDK event
    // has no STOP/display. Reset stale observations and write only the
    // compact failure state; never construct another large result.
    void wait_clock_failed_into(NetworkLoopResult& result) noexcept {
        result.turn.reset();result.wake.reset();
        result.state=wait_failure_state();
    }
    // Observe the additional clock sample used to compute a wait. A
    // regression between dispatch and wait is terminal too.
    [[nodiscard]] bool observe_wait_clock(std::optional<candidate::NetworkTick> now) noexcept {
        discard_local_read();
        if(busy_||failed_||input_lost_||notification_invalid_)return false;
        if(!now||(last_&&*now<*last_)){(void)wait_failure_state();return false;}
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
        const auto requested=bits==owner_status_read_bit?pending_read_id_:0;
        // Every other event (including coalesced STOP, display, work, loss
        // or malformed bits) supersedes the slot. A naked/cancelled status
        // bit can only produce ordinary scheduling, never a grant.
        discard_local_read();
        if(input_lost_){result.network.state=NetworkLoopState::input_lost;return result;}
        if(notification_invalid_){result.network.state=NetworkLoopState::notification_invalid;return result;}
        if(bits&owner_input_loss_bit){
            struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){b=true;}~Guard(){busy=false;}} guard(busy_);
            input_lost_=true;initialized_=false;display_pending_=false;wake_.reset();
            if(!failed_)root_.close();
            result.network.state=NetworkLoopState::input_lost;
            return result;
        }
        // Clock failure already closed the root. Preserve the terminal
        // result before any new STOP, presentation or work dispatch.
        if(failed_){result.network.state=NetworkLoopState::clock_failed;return result;}
        // The reserved slot is a typed local protocol. Unknown bits are
        // not a timeout or permission to drive known coalesced work.
        // Retire with logical STOP via close(), without a false STOP
        // receipt. Explicit input loss retains priority.
        if(bits&~owner_notification_mask){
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
        if(result.network.state!=NetworkLoopState::waiting)return result;
        if(!display_pending_){
            // Only an explicitly notified status identity on a quiet owner
            // turn can expose current local status.
            if(!result.network.wake)granted_read_id_=requested;
            return result;
        }
        display_pending_=false;
        struct Guard{bool& busy;explicit Guard(bool& b) noexcept:busy(b){b=true;}~Guard(){busy=false;}} guard(busy_);
        result.display=root_.local_dashboard();
        // A borrowed dashboard provider can return after the previously
        // observed wake. Re-sample before exposing presentation; a bad
        // clock retires the root just as it does after network work.
        const auto after=platform_monotonic_tick();
        if(!after||(last_&&*after<*last_)){
            result.display.reset();result.network=clock_failed();return result;
        }
        last_=after;
        // Consume the attempted request, not the due network turn. Keep
        // the original now-due wake even if the dashboard observed
        // retirement; the SDK adapter must not wait indefinitely. No
        // automatic display retry or coalesced network claim.
        if(wake_&&*after>=*wake_){result.display.reset();return result;}
        if(result.display->wifi==WifiConnectionState::retired||result.display->wifi==WifiConnectionState::closed){
            initialized_=false;wake_.reset();result.network.wake.reset();
        }
        return result;
    }
    // The caller owns one complete, non-overlapping result for this
    // serialized dispatch. No callback or producer observes its storage.
    // Reconstruct it from the by-value prvalue directly in that storage:
    // C++ guaranteed copy elision avoids a second full event temporary.
    // Retaining the NRVO-friendly dispatcher also avoids its earlier
    // assignment-into-caller frame expansion. No allocation or retry.
    void dispatch_notifications_into(std::uint32_t bits,NetworkOwnerEventResult& result) noexcept {
        static_assert(std::is_trivially_destructible_v<NetworkOwnerEventResult>);
        ::new (static_cast<void*>(&result)) NetworkOwnerEventResult(dispatch_notifications(bits));
    }
    // signaled bypasses the wake only for an explicit owner event/new work.
    // Early timer dispatch is cheap: no root/provider read. Missing or
    // regressed platform time terminates this adapter and closes the root.
    [[nodiscard]] NetworkLoopResult dispatch(bool signaled=false) noexcept {
        discard_local_read();
        if(busy_)return {};
        if(input_lost_)return {NetworkLoopState::input_lost,{},{}};
        if(notification_invalid_)return {NetworkLoopState::notification_invalid,{},{}};
        if(failed_)return {NetworkLoopState::clock_failed,{},{}};
        if(!active_||active_>monitor_)return {};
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
        if(!wake_&&turn.requires_wake())return clock_failed();
        return {NetworkLoopState::serviced,turn,wake_};
    }
};
}
#endif
