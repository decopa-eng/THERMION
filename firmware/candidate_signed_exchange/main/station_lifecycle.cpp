#include "station_lifecycle.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
namespace thm::qualification {
using namespace candidate;
using Phase=thm::WifiStartPhase;
bool SdkStationLifecycle::prepare(bool exclusive) noexcept {
    if(attempted_||retired_)return false;
    attempted_=true;
    if(!max_age_||!wake_.valid()||!exclusive||boot_.prepare(exclusive)!=thm::WifiBootResult::prepared){
        retire();return false;
    }
    auto* station=boot_.consume();
    if(!station){retire();return false;}
    events_.emplace(station,max_age_,wake_);
    stop_.emplace(station);
    if(!events_->attach_default()){retire();return false;}
    return true;
}
Phase SdkStationLifecycle::request_start(NetworkTick duration,bool exclusive,bool initial_clean,bool loss_accounted) noexcept {
    if(retired_||!events_||start_.phase()!=Phase::fresh)return Phase::failed;
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,duration);
    if(!deadline||!exclusive||!initial_clean||!loss_accounted){retire();return Phase::failed;}
    (void)events_->port().current(now);
    if(events_->start_evidence()!=StationStartEvidence::fresh){retire();return Phase::failed;}
    const auto fresh=platform_monotonic_tick();
    if(!platform_within_deadline(fresh,*now,*deadline)){retire();return Phase::failed;}
    const auto phase=start_.request(*fresh,*deadline,exclusive,initial_clean,loss_accounted);
    if(phase==Phase::failed)retire();
    return phase;
}
Phase SdkStationLifecycle::poll_start() noexcept {
    if(retired_||!events_)return Phase::failed;
    const auto now=platform_monotonic_tick();
    if(!now){retire();return Phase::failed;}
    (void)events_->port().current(now);
    const auto evidence=events_->start_evidence();
    if(evidence==StationStartEvidence::unavailable||!start_.clock_not_before(*now)){
        retire();return Phase::failed;
    }
    const bool observed=evidence==StationStartEvidence::observed;
    if(start_.phase()==Phase::start_observed){
        if(!observed){retire();return Phase::failed;}
        return start_.phase();
    }
    const auto phase=start_.poll(*now,observed);
    if(phase==Phase::failed){retire();return phase;}
    admitted_=phase==Phase::start_observed;
    return phase;
}
SdkStationEvents* SdkStationLifecycle::claim_application() noexcept {
    if(application_claimed_)return nullptr;
    auto* events=ready_events();
    if(!events)return nullptr;
    application_claimed_=true;return events;
}
SdkStationEvents* SdkStationLifecycle::ready_events() noexcept {
    return !retired_&&admitted_&&events_&&events_->attached()&&
        events_->start_evidence()==StationStartEvidence::observed?&*events_:nullptr;
}
bool SdkStationLifecycle::trial_ready(WifiSetupRequest const& request) noexcept {
    // Do not advance the shared network clock here; WifiSetupOwner has
    // already captured the transaction tick. The queue arm independently
    // rejects pending activity. External exclusivity must persist.
    return ready_events()&&request.sequence&&request.profile&&request.expected_generation;
}
void SdkStationLifecycle::retire() noexcept {
    retired_=true;admitted_=false;start_.invalidate();
    if(events_)(void)events_->stream_lost({});
}
bool SdkStationLifecycle::TeardownOps::handlers_attached() noexcept {
    return self.events_&&self.events_->attached();
}
thm::WifiRegistrationPhase SdkStationLifecycle::TeardownOps::close_handlers() noexcept {
    return self.events_&&self.events_->detach_default()?
        thm::WifiRegistrationPhase::closed:thm::WifiRegistrationPhase::quarantined;
}
thm::WifiStopPhase SdkStationLifecycle::TeardownOps::request_stop(std::uint64_t now,std::uint64_t deadline) noexcept {
    return self.stop_?self.stop_->request(now,deadline,true):thm::WifiStopPhase::failed;
}
thm::WifiStopPhase SdkStationLifecycle::TeardownOps::poll_stop(std::uint64_t now) noexcept {
    return self.stop_?self.stop_->poll(now):thm::WifiStopPhase::failed;
}
thm::WifiFencePhase SdkStationLifecycle::TeardownOps::begin_marker(std::uint64_t now,std::uint64_t deadline) noexcept {
    // WifiTeardown calls only after exact external producer receipt and
    // successful handler removal. Neither condition is inferred here.
    // The producer callback can block. Never arm the SDK marker using
    // its pre-callback time or extend the original teardown deadline.
    const auto fresh=platform_monotonic_tick();
    if(!platform_within_deadline(fresh,now,deadline))return thm::WifiFencePhase::failed;
    return self.drain_.begin(*fresh,deadline,true,true);
}
thm::WifiFencePhase SdkStationLifecycle::TeardownOps::poll_marker(std::uint64_t now) noexcept {
    return self.drain_.poll(now);
}
bool SdkStationLifecycle::TeardownOps::close_marker() noexcept {return self.drain_.close();}
thm::WifiTeardownPhase SdkStationLifecycle::begin_teardown(std::uint64_t attempt,NetworkTick duration,
    bool exclusive,bool consumers_retired) noexcept {
    if(teardown_.phase()!=thm::WifiTeardownPhase::fresh)return teardown_.phase();
    const auto start=platform_monotonic_tick();
    return begin_teardown_until(attempt,start,platform_deadline(start,duration),exclusive,consumers_retired);
}
thm::WifiTeardownPhase SdkStationLifecycle::begin_teardown_until(std::uint64_t attempt,
    std::optional<NetworkTick> start,std::optional<NetworkTick> deadline,
    bool exclusive,bool consumers_retired) noexcept {
    if(teardown_.phase()!=thm::WifiTeardownPhase::fresh)return teardown_.phase();
    // Publication revocation precedes handler removal and any radio stop.
    // Re-sample after root/profile/credential retirement and this call's
    // own publication revocation; never create a fresh duration budget.
    retire();
    const auto now=platform_monotonic_tick();
    const bool live=start&&deadline&&platform_within_deadline(now,*start,*deadline);
    TeardownOps ops{*this};
    return teardown_.begin(ops,attempt,now.value_or(0),deadline.value_or(0),
        exclusive&&stop_.has_value()&&live,consumers_retired);
}
thm::WifiTeardownPhase SdkStationLifecycle::poll_teardown() noexcept {
    TeardownOps ops{*this};
    const auto now=platform_monotonic_tick();
    if(!now){teardown_.cancel(ops);return teardown_.phase();}
    return teardown_.poll(ops,*now);
}
thm::WifiTeardownPhase SdkStationLifecycle::confirm_producers(void* context,ProducerSource source) noexcept {
    if(teardown_.phase()!=thm::WifiTeardownPhase::awaiting_producers)return teardown_.phase();
    TeardownOps ops{*this};
    const auto now=platform_monotonic_tick();
    if(!now||!context||!source){teardown_.cancel(ops);return teardown_.phase();}
    const auto receipt=source(context,*now);
    // The shared state machine validates exact attempt, tick and both
    // producer prerequisites before posting the ordered marker.
    return teardown_.confirm_producers(ops,receipt,*now);
}
void SdkStationLifecycle::cancel_teardown() noexcept {
    retire();TeardownOps ops{*this};teardown_.cancel(ops);
}
StationLifecycleWitness SdkStationLifecycle::witness() & noexcept {
    return {this,
        [](void* p,WifiSetupRequest const& r) noexcept{
            return static_cast<SdkStationLifecycle*>(p)->trial_ready(r);
        },
        [](void* p,WifiSetupRequest const&) noexcept{
            // Never promote disconnect acknowledgment to a producer fence.
            static_cast<SdkStationLifecycle*>(p)->retire();return false;
        }};
}
}
#endif
