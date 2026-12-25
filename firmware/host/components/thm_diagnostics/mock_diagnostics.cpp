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
DiagnosticSnapshot MockDiagnostics::snapshot() noexcept {
    auto const now=time();
    DiagnosticSnapshot out{};
    out.session=session_;out.count=count_;out.evicted=evicted_;out.rejected=rejected_;
    out.counters_saturated=saturated_;out.terminal=terminal_;out.evaluated_at=now;
    for(std::size_t i=0;i<count_;++i) {
        auto const& event=events_[(head_+i)%diagnostic_capacity];
        out.entries[i]={event,now?std::optional<Tick>{*now-event.observed_at}:std::nullopt};
    }
    return out;
}
}
