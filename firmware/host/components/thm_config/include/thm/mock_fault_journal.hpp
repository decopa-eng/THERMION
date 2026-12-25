#pragma once
#include "thm/fault_record_contracts.hpp"
namespace thm {
// Append-only reason union for host fixtures. No erase/clear path.
// Borrowed storage must outlive owner; serialized access only.
class MockFaultJournal final {
    FaultStoragePort storage_;
    std::uint64_t domain_;
    std::optional<FaultRecord> current_{};
    std::optional<FaultRecord> watermark_{};
    MockFaultMask pending_{};
    [[nodiscard]] FaultJournalOutcome outcome(FaultJournalStatus s,bool requested=false) const noexcept;
public:
    explicit MockFaultJournal(FaultStoragePort p,std::uint64_t domain) noexcept:storage_(p),domain_(domain){}
    MockFaultJournal(MockFaultJournal const&)=delete;
    MockFaultJournal& operator=(MockFaultJournal const&)=delete;
    [[nodiscard]] FaultJournalOutcome reload() noexcept;
    [[nodiscard]] FaultJournalOutcome record(MockFaultMask reasons) noexcept;
    // Fresh explicit read, no write/retry. A copied result is not a live lease.
    [[nodiscard]] FaultRestoreView restore_for_boot() noexcept;
};
}
