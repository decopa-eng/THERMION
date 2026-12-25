#include "thm/mock_local_ui.hpp"
#include <limits>
namespace thm {
LocalStopStatus MockLocalUi::stop() noexcept {
    if(!stop_.context || !stop_.stop) return LocalStopStatus::unavailable;
    stop_.stop(stop_.context);
    return LocalStopStatus::delivered_mock;
}
LocalInputResult MockLocalUi::notify_loss() noexcept {
    lost_=true;
    return {LocalInputStatus::stream_lost,{},stop()};
}
LocalInputResult MockLocalUi::input(LocalInputEvent const& e) noexcept {
    using S=LocalInputStatus;
    // Explicit loss from the local fixture must not be masked by bad metadata.
    if(e.loss) return notify_loss();
    if(lost_) return {S::stream_lost,{}};
    if(e.session!=session_ || e.sequence==0) return {S::invalid,{}};
    if(e.sequence>last_sequence_ && e.sequence-last_sequence_!=1)
        return notify_loss();
    if(e.sequence<=last_sequence_) return {S::replay,{}};
    last_sequence_=e.sequence;
    if(e.authority==0) return {S::invalid,{}};
    switch(e.intent) {
    case MockIntent::manual_heat: case MockIntent::local_auto:
    case MockIntent::user_fan: case MockIntent::drying: break;
    default:return {S::invalid,{}}; // STOP has its own ingress
    }
    if(!intent_.context || !intent_.submit || !stop_.context || !stop_.stop)
        return {S::unavailable,{}};
    return {S::forwarded,intent_.submit(intent_.context,
        {e.intent,MockSource::local,e.authority,e.sequence,e.expires_at})};
}
LocalDisplay MockLocalUi::project(DiagnosticSnapshot const& s) noexcept {
    LocalDisplay out{};
    // Only full bounded history is accepted for this projection.
    if(s.status!=DiagnosticReadStatus::full || s.session==0 ||
       s.count>diagnostic_capacity || s.retained_count!=s.count ||
       s.latest_sequence<s.count || (s.count==0 && s.latest_sequence!=0) ||
       s.missing_after_cursor!=0 ||
       (s.terminal&&s.evaluated_at)) return out;
    // A saturated rejected counter does not excuse impossible ring inventory.
    auto const expected=s.latest_sequence<diagnostic_capacity?s.latest_sequence:diagnostic_capacity;
    if(s.count!=expected || s.evicted!=s.latest_sequence-s.count) return out;
    for(std::size_t i=0;i<s.count;++i) {
        auto const& entry=s.entries[i];
        auto const& e=entry.event;
        if(e.session!=s.session || e.sequence!=s.latest_sequence-s.count+1+i) return {};
        if(i!=0 && e.captured_at<s.entries[i-1].event.captured_at) return {};
        if(s.evaluated_at) {
            if(e.captured_at>*s.evaluated_at || entry.age!=*s.evaluated_at-e.captured_at) return {};
        } else if(entry.age) return {};
        switch(e.signal) {
        case DiagnosticSignal::fault_observed:
            if(e.reasons==0 || (e.reasons&~known_fault_mask)!=0) return {};
            break;
        case DiagnosticSignal::startup: case DiagnosticSignal::stop_observed:
        case DiagnosticSignal::gate_denied: case DiagnosticSignal::storage_uncertain:
            if(e.reasons!=0) return {};
            break;
        default:return {};
        }
    }
    out.status=s.evaluated_at?LocalDisplayStatus::timed_history:LocalDisplayStatus::historical;
    out.session=s.session;out.retained=s.count;out.evicted=s.evicted;out.rejected=s.rejected;
    out.loss_known=true;out.counters_saturated=s.counters_saturated;
    out.snapshot_evaluated_at=s.evaluated_at;
    if(s.count!=0) {
        out.latest=s.entries[s.count-1].event;
        out.capture_age=s.entries[s.count-1].age;
    }
    return out;
}
}
