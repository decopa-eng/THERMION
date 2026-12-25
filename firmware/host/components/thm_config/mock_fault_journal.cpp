#include "thm/mock_fault_journal.hpp"
#include <limits>
namespace thm {
namespace {
constexpr bool matches(FaultRead const& read,FaultRecord const& expected) noexcept {
    return read.status==ConfigReadStatus::record && read.value && *read.value==expected;
}
}
FaultJournalOutcome MockFaultJournal::outcome(FaultJournalStatus s,bool requested) const noexcept {
    return {s,requested,current_,pending_};
}
FaultJournalOutcome MockFaultJournal::reload() noexcept {
    current_.reset();
    if(!storage_.valid()) return outcome(FaultJournalStatus::unavailable);
    auto const read=storage_.read(storage_.context);
    if(read.status!=ConfigReadStatus::record)
        return outcome(read.status==ConfigReadStatus::corrupt || read.value ?
                       FaultJournalStatus::invalid_record:FaultJournalStatus::unavailable);
    if(!read.value || !valid_fault_record(*read.value,domain_) ||
       (watermark_ && (read.value->revision<watermark_->revision ||
        (read.value->revision==watermark_->revision && *read.value!=*watermark_) ||
        (watermark_->reasons & ~read.value->reasons)!=0)))
        return outcome(FaultJournalStatus::invalid_record);
    current_=read.value;
    watermark_=current_;
    pending_ &= ~current_->reasons;
    return outcome(FaultJournalStatus::loaded);
}
FaultJournalOutcome MockFaultJournal::record(MockFaultMask reasons) noexcept {
    using S=FaultJournalStatus;
    if((reasons & ~known_fault_mask)!=0) return outcome(S::invalid_reasons);
    pending_|=reasons;
    if(!current_ || !storage_.valid()) return outcome(S::unavailable);
    auto const prior=*current_;
    auto const combined=prior.reasons|pending_;
    if(combined==prior.reasons) {
        if(!matches(storage_.read(storage_.context),prior)) {
            current_.reset();
            return outcome(S::uncertain);
        }
        pending_ &= ~prior.reasons;
        return outcome(S::unchanged);
    }
    if(prior.revision==std::numeric_limits<std::uint64_t>::max()) return outcome(S::exhausted);
    auto const next=FaultRecord{fault_record_schema,domain_,prior.revision+1,combined};
    current_.reset();
    auto const result=storage_.commit(storage_.context,prior,next);
    // One fresh read after every attempted commit. Only a definite
    // disposition and matching complete record can establish confirmation.
    // Retain pending reasons and the historical watermark on uncertainty.
    auto const committed=result==ConfigCommit::committed;
    auto const& expected=committed?next:prior;
    auto const confirmed=matches(storage_.read(storage_.context),expected);
    if(confirmed) {
        if(committed) {
            current_=expected;watermark_=expected;pending_ &= ~expected.reasons;
            return outcome(S::committed,true);
        }
        if(result==ConfigCommit::not_committed) {
            current_=expected;
            return outcome(S::not_committed,true);
        }
    }
    return outcome(S::uncertain,true);
}
FaultRestoreView MockFaultJournal::restore_for_boot() noexcept {
    (void)reload();
    auto const retained=(watermark_?watermark_->reasons:MockFaultMask{})|pending_;
    return {current_,retained,!current_||pending_!=0};
}
}
