#pragma once
#include "thm/config_contracts.hpp"
#include "thm/safety_contracts.hpp"
namespace thm {
inline constexpr std::uint32_t fault_record_schema=1;
inline constexpr std::uint32_t fault_record_contract_revision=2;
inline constexpr MockFaultMask known_fault_mask=(1U<<21)-1U;
struct FaultRecord {
    std::uint32_t schema{};
    std::uint64_t domain{}; // fixed synthetic storage namespace, not mode authority
    std::uint64_t revision{};
    MockFaultMask reasons{};
    constexpr bool operator==(FaultRecord const&) const noexcept=default;
};
[[nodiscard]] constexpr bool valid_fault_record(FaultRecord const& r,std::uint64_t domain) noexcept {
    return domain!=0 && r.schema==fault_record_schema && r.domain==domain &&
        r.revision!=0 && (r.reasons & ~known_fault_mask)==0;
}
struct FaultRead {
    ConfigReadStatus status{};
    std::optional<FaultRecord> value{};
};
struct FaultStoragePort {
    void* context{};
    FaultRead (*read)(void*) noexcept{};
    ConfigCommit (*commit)(void*,FaultRecord const&,FaultRecord const&) noexcept{};
    [[nodiscard]] bool valid() const noexcept {return context&&read&&commit;}
};
enum class FaultJournalStatus : std::uint8_t {
    unavailable, invalid_record, loaded, invalid_reasons, unchanged,
    exhausted, committed, not_committed, uncertain
};
struct FaultJournalOutcome {
    FaultJournalStatus status{};
    bool persistence_requested{};
    std::optional<FaultRecord> confirmed{};
    MockFaultMask pending{};
};
// Not a permit or durable-clear operation. Absent/corrupt/uncertain is not clean.
struct FaultRestoreView {
    std::optional<FaultRecord> record{};
    MockFaultMask retained_reasons{}; // historical/volatile reasons, not durable confirmation
    bool unresolved{true};
};
}
