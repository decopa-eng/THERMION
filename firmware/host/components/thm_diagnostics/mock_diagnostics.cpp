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
    if(cursor) {
        if(session_==0 || cursor->session!=session_ || cursor->after_sequence>sequence_) {
            out.status=DiagnosticReadStatus::invalid_cursor;
            return out;
        }
        out.status=DiagnosticReadStatus::incremental;
        if(count_!=0) {
            auto const oldest=events_[head_].sequence;
            if(cursor->after_sequence<oldest-1) {
                out.status=DiagnosticReadStatus::gap;
                out.missing_after_cursor=oldest-1-cursor->after_sequence;
            }
        }
    }
    for(std::size_t i=0;i<count_;++i) {
        auto const& event=events_[(head_+i)%diagnostic_capacity];
        if(cursor && event.sequence<=cursor->after_sequence) continue;
        out.entries[out.count++]={event,now?std::optional<Tick>{*now-event.captured_at}:std::nullopt};
    }
    return out;
}
}
