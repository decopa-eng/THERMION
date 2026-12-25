#pragma once
#include "thm/wifi_registration.hpp"
#include "thm/wifi_stop_witness.hpp"
#include "thm/wifi_drain_fence.hpp"
namespace thm {
enum class WifiTeardownPhase : std::uint8_t {
    fresh, checking_handlers, stopping, awaiting_producers, draining, checking_close, sequence_complete, failed
};
struct WifiProducerReceipt {
    std::uint64_t attempt{},observed_at{};
    bool producers_quiescent{},upstream_loss_accounted{};
};
// One control task, non-reentrant, one lifetime/attempt and one fixed Ops
// instance. External receipts are prerequisites, not manufactured evidence.
// Sequence completion is historical, never release or reconnect authority.
class WifiTeardown final {
    std::uint64_t attempt_{},last_{},deadline_{};
    WifiTeardownPhase phase_{WifiTeardownPhase::fresh};
    template<class Ops> WifiTeardownPhase fail(Ops& ops) noexcept {
        if(phase_==WifiTeardownPhase::draining)(void)ops.close_marker();
        phase_=WifiTeardownPhase::failed;return phase_;
    }
    [[nodiscard]] bool current(std::uint64_t now) noexcept {
        if(now<last_||now>=deadline_)return false;
        last_=now;return true;
    }
public:
    WifiTeardown() noexcept=default;
    WifiTeardown(WifiTeardown const&)=delete;
    WifiTeardown& operator=(WifiTeardown const&)=delete;
    [[nodiscard]] WifiTeardownPhase phase() const noexcept {return phase_;}
    template<class Ops> [[nodiscard]] WifiTeardownPhase begin(Ops& ops,
        std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
        bool exclusive_sta,bool publication_revoked) noexcept {
        if(phase_!=WifiTeardownPhase::fresh)return phase_;
        bool const attached=ops.handlers_attached();
        // Retire our own collector even when the external prerequisites fail.
        // Never stop a driver with missing ownership/publication evidence.
        if(ops.close_handlers()!=WifiRegistrationPhase::closed||!attached||
           !attempt||now>=deadline||!exclusive_sta||!publication_revoked)
            return fail(ops);
        attempt_=attempt;last_=now;deadline_=deadline;
        // Unregister can block. Do not issue another SDK operation using
        // the clock sample from before it; require a new control poll.
        phase_=WifiTeardownPhase::checking_handlers;return phase_;
    }
    template<class Ops> [[nodiscard]] WifiTeardownPhase poll(Ops& ops,std::uint64_t now) noexcept {
        if(phase_==WifiTeardownPhase::fresh||phase_==WifiTeardownPhase::failed||
           phase_==WifiTeardownPhase::sequence_complete)return phase_;
        if(!current(now))return fail(ops);
        if(phase_==WifiTeardownPhase::checking_handlers){
            if(ops.request_stop(now,deadline_)!=WifiStopPhase::waiting)return fail(ops);
            phase_=WifiTeardownPhase::stopping;
        }else if(phase_==WifiTeardownPhase::stopping){
            auto const s=ops.poll_stop(now);
            if(s==WifiStopPhase::observed_down)phase_=WifiTeardownPhase::awaiting_producers;
            else if(s!=WifiStopPhase::waiting)return fail(ops);
        }else if(phase_==WifiTeardownPhase::draining){
            auto const s=ops.poll_marker(now);
            if(s==WifiFencePhase::observed){
                // Set state before close so failed removal is never retried.
                phase_=WifiTeardownPhase::checking_close;
                if(!ops.close_marker())return fail(ops);
            }else if(s!=WifiFencePhase::pending)return fail(ops);
        }else if(phase_==WifiTeardownPhase::checking_close){
            // Require a separate clock observation after SDK unregister.
            phase_=WifiTeardownPhase::sequence_complete;
        }
        return phase_;
    }
    template<class Ops> [[nodiscard]] WifiTeardownPhase confirm_producers(Ops& ops,
        WifiProducerReceipt r,std::uint64_t now) noexcept {
        if(phase_!=WifiTeardownPhase::awaiting_producers)return phase_;
        // last_ includes all prior polls. A receipt must be current to this
        // serialized turn, never an earlier observation relabeled as fresh.
        if(r.attempt!=attempt_||r.observed_at!=now||!r.producers_quiescent||
           !r.upstream_loss_accounted||!current(now))return fail(ops);
        phase_=WifiTeardownPhase::draining;
        if(ops.begin_marker(now,deadline_)!=WifiFencePhase::pending)return fail(ops);
        return phase_;
    }
    template<class Ops> void cancel(Ops& ops) noexcept {
        if(phase_==WifiTeardownPhase::sequence_complete||phase_==WifiTeardownPhase::failed)return;
        if(phase_==WifiTeardownPhase::fresh)(void)ops.close_handlers();
        (void)fail(ops);
    }
};
}
