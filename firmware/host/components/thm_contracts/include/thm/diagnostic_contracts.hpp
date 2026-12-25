#pragma once
#include "thm/fault_record_contracts.hpp"
#include <array>
namespace thm {
inline constexpr std::uint32_t diagnostic_mock_revision=1;
inline constexpr std::size_t diagnostic_capacity=8; // fixture, not a product RAM budget
enum class DiagnosticSignal : std::uint8_t {
    startup, stop_observed, fault_observed, gate_denied, storage_uncertain
};
struct DiagnosticEvent {
    std::uint64_t session{};
    std::uint64_t sequence{};
    Tick observed_at{}; // logical ticks, no physical unit or wall time
    DiagnosticSignal signal{};
    MockFaultMask reasons{};
    constexpr bool operator==(DiagnosticEvent const&) const noexcept=default;
};
enum class DiagnosticStatus : std::uint8_t { recorded, invalid_event, unavailable, terminal };
struct DiagnosticEntry {
    DiagnosticEvent event{};
    std::optional<Tick> age{};
};
struct DiagnosticSnapshot {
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
