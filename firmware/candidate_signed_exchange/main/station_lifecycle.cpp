#include "station_lifecycle.hpp"
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
namespace thm::qualification {
using namespace candidate;
using Phase=thm::WifiStartPhase;
bool SdkStationLifecycle::prepare(bool exclusive) noexcept {
    if(attempted_||retired_)return false;
    attempted_=true;
    if(!max_age_||!exclusive||boot_.prepare(exclusive)!=thm::WifiBootResult::prepared){
        retire();return false;
    }
    auto* station=boot_.consume();
    if(!station){retire();return false;}
    events_.emplace(station,max_age_);
    if(!events_->attach_default()){retire();return false;}
    return true;
}
Phase SdkStationLifecycle::request_start(NetworkTick duration,bool exclusive,bool initial_clean,bool loss_accounted) noexcept {
    if(retired_||!events_||start_.phase()!=Phase::fresh)return Phase::failed;
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,duration);
    if(!deadline||!exclusive||!initial_clean||!loss_accounted){retire();return Phase::failed;}
    (void)events_->port().current(now);
    if(events_->start_evidence()!=StationStartEvidence::fresh){retire();return Phase::failed;}
    const auto phase=start_.request(*now,*deadline,exclusive,initial_clean,loss_accounted);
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
bool SdkStationLifecycle::trial_ready(WifiSetupRequest const& request) noexcept {
    // Do not advance the shared network clock here; WifiSetupOwner has
    // already captured the transaction tick. The queue arm independently
    // rejects pending activity. External exclusivity must persist.
    return !retired_&&admitted_&&events_&&events_->first_start().has_value()&&
        request.sequence&&request.profile&&request.expected_generation;
}
void SdkStationLifecycle::retire() noexcept {
    retired_=true;admitted_=false;start_.invalidate();
    if(events_)(void)events_->stream_lost({});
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
