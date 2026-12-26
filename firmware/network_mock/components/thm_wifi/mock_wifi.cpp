#include "thm/mock_wifi_supervision.hpp"
#include <limits>
namespace thm {
MockWifi::MockWifi(LinkPolicy p) noexcept : policy_(p), next_delay_(p.initial_retry) {
    if(p.connect_timeout==0 || p.initial_retry==0 || p.maximum_retry<p.initial_retry ||
       p.maximum_attempts==0) {
        terminal_=true; phase_=LinkPhase::faulted;
    }
}
void MockWifi::retire(bool terminal) noexcept {
    terminal_=terminal_||terminal;
    deadline_.reset();
    if(cleanup_) phase_=LinkPhase::retiring;
    else phase_=bad_clock_?LinkPhase::faulted:LinkPhase::stopped;
}
bool MockWifi::time(Tick t) noexcept {
    if(bad_clock_) return false;
    if(now_ && t<*now_) {
        bad_clock_=true; retire(true); return false;
    }
    now_=t;
    return true;
}
bool MockWifi::schedule(Tick t, Tick delay) noexcept {
    if(delay>std::numeric_limits<Tick>::max()-t) {
        bad_clock_=true; retire(true); return false;
    }
    deadline_=t+delay; return true;
}
LinkResult MockWifi::begin(Tick t) noexcept {
    if(cleanup_||terminal_||attempts_>=policy_.maximum_attempts) return LinkResult::unavailable;
    if(!schedule(t,policy_.connect_timeout)) return LinkResult::unavailable;
    ++attempts_;
    cleanup_=true; phase_=LinkPhase::connecting;
    return LinkResult::accepted;
}
LinkResult MockWifi::start(Tick t) noexcept {
    if(!time(t)) return LinkResult::unavailable;
    if(phase_!=LinkPhase::idle) return LinkResult::rejected;
    return begin(t);
}
LinkResult MockWifi::poll(Tick t) noexcept {
    if(!time(t)) return LinkResult::unavailable;
    if(!deadline_ || t<*deadline_) return LinkResult::ignored;
    if(phase_==LinkPhase::backoff) return begin(t);
    if(phase_==LinkPhase::connecting||phase_==LinkPhase::associated) {
        retire(false); return LinkResult::retired;
    }
    return LinkResult::ignored;
}
LinkResult MockWifi::event(LinkEvent e, Tick t) noexcept {
    if(!time(t)) return LinkResult::unavailable;
    if((phase_==LinkPhase::connecting||phase_==LinkPhase::associated) &&
       deadline_ && t>=*deadline_) { retire(false); return LinkResult::retired; }
    if(!cleanup_ || phase_==LinkPhase::retiring || e.attempt!=attempts_) return LinkResult::ignored;
    if(e.sequence==0) { retire(false); return LinkResult::retired; }
    // Only association and IP-ready transitions can be accepted.
    std::uint64_t const sequence=phase_==LinkPhase::ip_ready?2U:
        (phase_==LinkPhase::associated?1U:0U);
    if(e.sequence<sequence) return LinkResult::ignored;
    if(e.sequence==sequence) {
        if((sequence==1&&e.kind==LinkEventKind::associated)||
           (sequence==2&&e.kind==LinkEventKind::ip_ready)) return LinkResult::ignored;
        retire(false); return LinkResult::retired;
    }
    // The phase-derived sequence is at most two; addition cannot wrap.
    // Compare the full-width incoming identity without a wide subtraction.
    if(e.sequence!=sequence+1) { retire(false); return LinkResult::retired; }
    switch(e.kind) {
    case LinkEventKind::associated:
        if(phase_==LinkPhase::connecting) { phase_=LinkPhase::associated; return LinkResult::accepted; }
        break;
    case LinkEventKind::ip_ready:
        if(phase_==LinkPhase::associated) { phase_=LinkPhase::ip_ready; deadline_.reset(); return LinkResult::accepted; }
        break;
    case LinkEventKind::ip_changed:
    case LinkEventKind::disconnected:
    case LinkEventKind::failed:
        retire(false); return LinkResult::retired;
    }
    // Unexpected ordering or unknown kind revokes the link; no inferred recovery.
    retire(false); return LinkResult::retired;
}
void MockWifi::notify_loss() noexcept {
    if(cleanup_) retire(false);
}
void MockWifi::stop() noexcept {
    if(phase_!=LinkPhase::faulted) retire(true);
}
LinkResult MockWifi::cleanup_complete(std::uint64_t a, Tick t) noexcept {
    // Clock failure cannot prevent a matching cleanup acknowledgement from
    // retiring ownership, but must prevent reconnect.
    auto const matching=cleanup_&&phase_==LinkPhase::retiring&&a==attempts_;
    auto const clock_ok=time(t);
    if(!matching) return LinkResult::ignored;
    cleanup_=false;
    if(!clock_ok||terminal_||attempts_>=policy_.maximum_attempts) {
        terminal_=true; phase_=bad_clock_?LinkPhase::faulted:LinkPhase::stopped;
        return LinkResult::accepted;
    }
    if(!schedule(t,next_delay_)) return LinkResult::accepted;
    // Saturate before addition; never wrap the retry delay.
    auto const room=policy_.maximum_retry-next_delay_;
    next_delay_+=next_delay_>room?room:next_delay_;
    phase_=LinkPhase::backoff;
    return LinkResult::accepted;
}
LinkView MockWifi::view() const noexcept {
    auto const ip=phase_==LinkPhase::ip_ready;
    return {phase_,attempts_,attempts_,deadline_,
            phase_==LinkPhase::associated||ip,ip,cleanup_,
            ip?std::optional<std::uint64_t>{attempts_}:std::nullopt};
}
}

namespace thm {
void MockWifiIngress::clear() noexcept {
    // Private ring records contain only attribution metadata, not credentials.
    // Reset logical occupancy; post overwrites each slot before it is readable.
    head_=0;count_=0;
}
void MockWifiIngress::lose() noexcept {
    clear();owner_.notify_loss();
}
LinkResult MockWifiIngress::start(Tick now) noexcept {
    auto const result=owner_.start(now);
    if(owner_.phase()==LinkPhase::retiring)clear();
    return result;
}
WifiIngressResult MockWifiIngress::post(LinkEvent e) noexcept {
    // Serialized owner state: no callbacks or intervening mutations between
    // these reads. Avoid materializing the public readiness snapshot.
    auto const phase=owner_.phase();
    auto const attempt=owner_.attempt();
    if(!owner_.cleanup_required()||phase==LinkPhase::retiring)return WifiIngressResult::unavailable;
    if(e.attempt&&e.attempt<attempt)return WifiIngressResult::ignored;
    if(e.attempt!=attempt||!e.sequence||
       (e.kind!=LinkEventKind::associated&&e.kind!=LinkEventKind::ip_ready)){
        lose();return WifiIngressResult::lost;
    }
    // A published ready interval must never disappear and reappear just
    // because an exact positive callback was replayed. The ready phase
    // already establishes sequence 2; older positive events are historical.
    if(phase==LinkPhase::ip_ready){
        if(e.sequence<2||(e.sequence==2&&e.kind==LinkEventKind::ip_ready))
            return WifiIngressResult::ignored;
        lose();return WifiIngressResult::lost;
    }
    if(count_==capacity_){
        lose();return WifiIngressResult::lost;
    }
    pending_[(head_+count_)%capacity_]=e;
    ++count_;return WifiIngressResult::queued;
}
void MockWifiIngress::notify_loss() noexcept {lose();}
LinkResult MockWifiIngress::service(Tick now) noexcept {
    auto const result=owner_.poll(now);
    if(result==LinkResult::retired||result==LinkResult::unavailable||
       owner_.phase()==LinkPhase::retiring){
        clear();return result;
    }
    if(!count_)return result;
    auto const e=pending_[head_];
    head_=(head_+1)%capacity_;--count_;
    auto const delivered=owner_.event(e,now);
    if(owner_.phase()==LinkPhase::retiring||delivered==LinkResult::unavailable)clear();
    return delivered;
}
std::optional<LinkView> MockWifiIngress::observation() const noexcept {
    if(count_)return std::nullopt;
    return owner_.view();
}
LinkResult MockWifiIngress::cleanup_complete(std::uint64_t attempt,bool quiescent,Tick now) noexcept {
    if(!quiescent)return LinkResult::rejected;
    auto const result=owner_.cleanup_complete(attempt,now);
    if(owner_.phase()==LinkPhase::retiring||result==LinkResult::accepted)clear();
    return result;
}
void MockWifiIngress::stop() noexcept {clear();owner_.stop();}
}

namespace thm {
void MockWifiSupervision::clear_health() noexcept {
    expected_.reset();until_.reset();last_finished_=0;
}
void MockWifiSupervision::lose() noexcept {
    clear_health();ingress_.notify_loss();
}
void MockWifiSupervision::sync(std::optional<LinkView> const& view,Tick now) noexcept {
    if(view&&view->attempt!=attempt_){
        clear_health();attempt_=view->attempt;attempt_started_=now;
    }
    auto const phase=ingress_.phase();
    if(phase!=LinkPhase::connecting&&phase!=LinkPhase::associated&&phase!=LinkPhase::ip_ready)
        clear_health();
}
LinkResult MockWifiSupervision::start(Tick now) noexcept {
    if(!max_age_){stop();return LinkResult::unavailable;}
    auto const result=ingress_.start(now);
    sync(ingress_.observation(),now);return result;
}
WifiIngressResult MockWifiSupervision::post(LinkEvent event,std::optional<WifiIpv4Tuple> tuple) noexcept {
    auto const phase=ingress_.phase();
    bool const active=phase==LinkPhase::connecting||phase==LinkPhase::associated||phase==LinkPhase::ip_ready;
    if(active&&event.attempt==attempt_){
        if(event.kind==LinkEventKind::ip_ready){
            if(!tuple||!tuple->address||(expected_&&*expected_!=*tuple)){
                lose();return WifiIngressResult::lost;
            }
        }else if(tuple){
            lose();return WifiIngressResult::lost;
        }
    }
    auto const result=ingress_.post(event);
    if(result==WifiIngressResult::lost){clear_health();return result;}
    if(active&&event.attempt==attempt_&&event.kind==LinkEventKind::ip_ready&&
       (result==WifiIngressResult::queued||result==WifiIngressResult::ignored))expected_=tuple;
    return result;
}
bool MockWifiSupervision::valid_sample(WifiHealthEvidence const& e,Tick now) const noexcept {
    return expected_&&e.attempt==attempt_&&e.expected==*expected_&&
        e.verdict==WifiHealthVerdict::no_contradiction&&attempt_started_<=e.started&&
        e.started<=e.finished&&e.finished<=now&&
        max_age_<=std::numeric_limits<Tick>::max()-e.started&&now-e.started<max_age_;
}
std::optional<LinkView> MockWifiSupervision::service(Tick now,std::optional<WifiHealthEvidence> sample) noexcept {
    (void)ingress_.service(now);
    auto const view=ingress_.observation();
    sync(view,now);
    // Never discard contradictory evidence because a callback tail is pending.
    // Positive samples before publishable readiness are never banked.
    if(sample&&expected_&&!valid_sample(*sample,now)){
        lose();return ingress_.observation();
    }
    if(!view||!view->link_token)return view;
    bool valid=expected_.has_value()&&(!until_||now<*until_);
    if(valid&&sample){
        auto const& e=*sample;
        auto const deadline=e.started+max_age_;
        if(until_){
            auto const previous_start=*until_-max_age_;
            // Serialized queries cannot overlap; exact replay cannot renew.
            valid=e.started==previous_start?e.finished==last_finished_:
                e.started>previous_start&&e.started>=last_finished_;
        }
        if(valid){until_=deadline;last_finished_=e.finished;}
    }
    if(!valid||!until_){lose();return ingress_.observation();}
    return view;
}
void MockWifiSupervision::notify_loss() noexcept {lose();}
LinkResult MockWifiSupervision::cleanup_complete(std::uint64_t attempt,bool quiescent,Tick now) noexcept {
    auto const result=ingress_.cleanup_complete(attempt,quiescent,now);
    sync(ingress_.observation(),now);return result;
}
void MockWifiSupervision::stop() noexcept {clear_health();ingress_.stop();}
}
