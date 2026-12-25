#pragma once
#include "thm/fault_record_contracts.hpp"
#include <array>
namespace thm {
inline constexpr std::uint32_t diagnostic_mock_revision=2;
inline constexpr std::size_t diagnostic_capacity=8; // fixture, not a product RAM budget
enum class DiagnosticSignal : std::uint8_t {
    startup, stop_observed, fault_observed, gate_denied, storage_uncertain
};
struct DiagnosticEvent {
    std::uint64_t session{};
    std::uint64_t sequence{};
    Tick captured_at{}; // logger capture tick, NOT producer event time
    DiagnosticSignal signal{};
    MockFaultMask reasons{};
    constexpr bool operator==(DiagnosticEvent const&) const noexcept=default;
};
enum class DiagnosticStatus : std::uint8_t { recorded, invalid_event, unavailable, terminal };
struct DiagnosticEntry {
    DiagnosticEvent event{};
    std::optional<Tick> age{}; // capture age only
};
struct DiagnosticCursor {
    std::uint64_t session{};
    std::uint64_t after_sequence{};
};
enum class DiagnosticReadStatus : std::uint8_t {
    full, incremental, gap, invalid_cursor
};
struct DiagnosticSnapshot {
    DiagnosticReadStatus status{DiagnosticReadStatus::full};
    std::size_t retained_count{};
    std::uint64_t latest_sequence{};
    std::uint64_t missing_after_cursor{}; // retained history gap, not rejected count
    std::uint64_t session{};
    std::array<DiagnosticEntry,diagnostic_capacity> entries{};
    std::size_t count{};
    std::uint64_t evicted{};
    std::uint64_t rejected{};
    bool counters_saturated{};
    bool terminal{};
    std::optional<Tick> evaluated_at{};
};
}
