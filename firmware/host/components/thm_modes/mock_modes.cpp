#include "thm/mock_modes.hpp"
#include <limits>
namespace thm {
MockModes::MockModes(std::uint64_t config) noexcept : config_(config) {
    if(config_==0) state_.terminal=true;
}
void MockModes::rotate() noexcept {
    if(state_.generation==std::numeric_limits<std::uint64_t>::max()) {
        state_.terminal=true;
        state_.ready=false;
        state_.intent=MockIntent::stopped;
        state_.expires_at.reset();
        return;
    }
    ++state_.generation;
    last_sequence_=0;
}
void MockModes::revoke() noexcept {
    state_.intent=MockIntent::stopped;
    state_.expires_at.reset();
    rotate();
}
void MockModes::stop() noexcept {
    if(!state_.terminal) revoke();
}
ModeView MockModes::observe(ModeEvidence const& e) noexcept {
    if(state_.terminal) return state_;
    if(!e.now || (last_now_ && *e.now<*last_now_)) {
        revoke();
        state_.ready=false;
        state_.terminal=true;
        return state_;
    }
    last_now_=e.now;
    bool const ready=e.config_generation==config_ && e.local_source_available && e.safety_clear;
    // Both edges invalidate prior commands, even while stopped.
    if(ready!=state_.ready) {
        revoke();
        if(!state_.terminal) state_.ready=ready;
    } else if(state_.expires_at && *e.now>=*state_.expires_at) {
        revoke();
    }
    return state_;
}
ModeResult MockModes::submit(ModeRequest const& r,ModeEvidence const& e) noexcept {
    (void)observe(e);
    if(state_.terminal) return ModeResult::terminal;
    if(r.source!=MockSource::local) return ModeResult::unsupported;
    if(!state_.ready) return ModeResult::unavailable;
    if(r.generation!=state_.generation) return ModeResult::stale_generation;
    if(r.sequence==0) return ModeResult::invalid_request;
    if(r.sequence<=last_sequence_) return ModeResult::replay;
    // Consume current-generation sequence even for a denied local request.
    last_sequence_=r.sequence;
    switch(r.intent) {
    case MockIntent::stopped: return ModeResult::invalid_request; // dedicated STOP only
    case MockIntent::manual_heat: case MockIntent::local_auto:
    case MockIntent::user_fan: case MockIntent::drying: break;
    default: return ModeResult::unsupported;
    }
    if(!state_.stop_asserted()) return ModeResult::busy;
    if(*e.now>=r.expires_at) return ModeResult::expired;
    rotate();
    if(state_.terminal) return ModeResult::terminal;
    state_.intent=r.intent;
    state_.expires_at=r.expires_at;
    return ModeResult::admitted_mock;
}
}
