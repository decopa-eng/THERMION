#include "thm/mock_diagnostics.hpp"
#include <limits>
namespace thm {
namespace {
constexpr bool valid(DiagnosticSignal signal,MockFaultMask reasons) noexcept {
    switch(signal) {
    case DiagnosticSignal::fault_observed:
        return reasons!=0 && (reasons&~known_fault_mask)==0;
    case DiagnosticSignal::startup: case DiagnosticSignal::stop_observed:
    case DiagnosticSignal::gate_denied: case DiagnosticSignal::storage_uncertain:
        return reasons==0;
    default: return false;
    }
}
}
void MockDiagnostics::increment(std::uint64_t& n) noexcept {
    if(n==std::numeric_limits<std::uint64_t>::max()) saturated_=true;
    else ++n;
}
std::optional<Tick> MockDiagnostics::time() noexcept {
    if(terminal_) return {};
    auto const now=clock_.now();
    if(!now) return {};
    if(last_now_&&*now<*last_now_) {terminal_=true;return {};}
    last_now_=now;
    return now;
}
DiagnosticStatus MockDiagnostics::record(DiagnosticSignal signal,MockFaultMask reasons) noexcept {
    using S=DiagnosticStatus;
    auto const now=time();
    if(terminal_) {increment(rejected_);return S::terminal;}
    if(!now) {increment(rejected_);return S::unavailable;}
    if(!valid(signal,reasons)) {increment(rejected_);return S::invalid_event;}
    if(sequence_==std::numeric_limits<std::uint64_t>::max()) {
        terminal_=true;increment(rejected_);return S::terminal;
    }
    auto const slot=(head_+count_)%diagnostic_capacity;
    events_[slot]={session_,++sequence_,*now,signal,reasons};
    if(count_==diagnostic_capacity) {
        head_=(head_+1)%diagnostic_capacity;
        increment(evicted_);
    } else ++count_;
    return S::recorded;
}
DiagnosticSnapshot MockDiagnostics::snapshot(std::optional<DiagnosticCursor> cursor) noexcept {
    auto const now=time();
    DiagnosticSnapshot out{};
    out.session=session_;out.retained_count=count_;out.latest_sequence=sequence_;
    out.evicted=evicted_;out.rejected=rejected_;
    out.counters_saturated=saturated_;out.terminal=terminal_;out.evaluated_at=now;
    std::size_t first=0;
    if(cursor) {
        if(session_==0 || cursor->session!=session_ || cursor->after_sequence>sequence_) {
            out.status=DiagnosticReadStatus::invalid_cursor;
            return out;
        }
        out.status=DiagnosticReadStatus::incremental;
        if(count_!=0) {
            // Successful captures alone advance sequence_; the retained
            // ring is a contiguous suffix of that sequence, including after
            // terminal clock faults. Avoid reading the oldest event here.
            auto const before_oldest=sequence_-count_;
            if(cursor->after_sequence<before_oldest) {
                out.status=DiagnosticReadStatus::gap;
                out.missing_after_cursor=before_oldest-cursor->after_sequence;
            } else {
                // Retained sequences are contiguous: record() increments
                // only on success, never wraps, and evicts only the oldest.
                // after_sequence <= sequence_ was checked above. Clamp
                // before narrowing, even if the private invariant changes.
                auto const skip=cursor->after_sequence-before_oldest;
                first=skip>=count_?count_:static_cast<std::size_t>(skip);
            }
        }
    }
    // Copy just the requested contiguous suffix. Write fields into the
    // already value-initialized destination; no DiagnosticEntry temporary.
    for(std::size_t i=first;i<count_;++i) {
        auto const& event=events_[(head_+i)%diagnostic_capacity];
        auto& entry=out.entries[out.count++];
        entry.event=event;
        if(now) entry.age.emplace(*now-event.captured_at);
    }
    return out;
}
}
