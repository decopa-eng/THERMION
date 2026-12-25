#include "thm/mock_wifi.hpp"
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
    if(e.sequence-sequence!=1) { retire(false); return LinkResult::retired; }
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
