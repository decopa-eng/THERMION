#pragma once
#include "thm/diagnostic_contracts.hpp"
// Canonical target sampler data contract; the isolated workspace stages only this header.
// The host fixture supplies explicitly generated values, never invokes the device sampler.
#include "../../../sdk_wifi_probe/sdk_resource_sample.hpp"
#include <cstdint>
#include <optional>

namespace thm::qualification {
enum class DiagnosticPresentationState : std::uint8_t { unavailable, current, stale, invalid };
enum class FixtureReset : std::uint8_t { unavailable, power_on, software_reset, watchdog };
inline constexpr std::uint64_t diagnostic_wire_max=9007199254740991ULL;
inline constexpr Tick diagnostic_fixture_max_age=100;
inline constexpr std::uint64_t diagnostic_ram_max_age_us=10000;
struct DiagnosticHistoryView {
    DiagnosticPresentationState state{};
    DiagnosticSnapshot snapshot{};
};
[[nodiscard]] constexpr bool known_diagnostic_signal(DiagnosticSignal signal,MockFaultMask reasons) noexcept {
    switch(signal){
    case DiagnosticSignal::fault_observed:return reasons!=0&&(reasons&~known_fault_mask)==0;
    case DiagnosticSignal::startup:case DiagnosticSignal::stop_observed:
    case DiagnosticSignal::gate_denied:case DiagnosticSignal::storage_uncertain:return reasons==0;
    default:return false;
    }
}
// A full, serialized owner snapshot only. Never preserve stale payloads,
// create persistent history, acknowledge a fault, or infer device state.
[[nodiscard]] constexpr DiagnosticHistoryView present_diagnostic_history(
    DiagnosticSnapshot const& snapshot,std::uint64_t session,std::optional<Tick> now) noexcept {
    using S=DiagnosticPresentationState;
    if(!now||!snapshot.evaluated_at||snapshot.terminal)return {S::unavailable,{}};
    if(!session||snapshot.session!=session||*now<*snapshot.evaluated_at||
       snapshot.status!=DiagnosticReadStatus::full||
       snapshot.count>diagnostic_capacity||snapshot.count!=snapshot.retained_count||
       snapshot.latest_sequence<snapshot.count||
       snapshot.latest_sequence>diagnostic_wire_max||snapshot.rejected>diagnostic_wire_max||
       snapshot.evicted!=snapshot.latest_sequence-snapshot.count||
       snapshot.missing_after_cursor||snapshot.counters_saturated)return {S::invalid,{}};
    for(std::size_t i=0;i<snapshot.count;++i){
        auto const& entry=snapshot.entries[i];auto const& event=entry.event;
        if(event.session!=session||event.sequence!=snapshot.latest_sequence-snapshot.count+i+1||
           !entry.age||event.captured_at>*snapshot.evaluated_at||
           *entry.age!=*snapshot.evaluated_at-event.captured_at||
           (i&&event.captured_at<snapshot.entries[i-1].event.captured_at)||
           !known_diagnostic_signal(event.signal,event.reasons))return {S::invalid,{}};
    }
    if(*now-*snapshot.evaluated_at>diagnostic_fixture_max_age)return {S::stale,{}};
    auto result=snapshot;
    for(std::size_t i=0;i<result.count;++i){
        const auto age=*now-result.entries[i].event.captured_at;
        if(age>diagnostic_wire_max)return {S::invalid,{}};
        result.entries[i].age=age;
    }
    result.evaluated_at=now;
    return {S::current,result};
}
// Reset metadata is a generated fixture observation, tied to the exact
// current history session. Contradictory, unbound or stale evidence is absent.
struct FixtureResetEvidence {
    FixtureReset reason{};
    std::uint64_t session{};
    Tick captured_at{};
    bool ambiguous{};
};
struct FixtureResetView {
    FixtureReset reason{};
    std::optional<Tick> age{};
};
[[nodiscard]] constexpr FixtureResetView present_fixture_reset(
    DiagnosticHistoryView const& history,std::optional<FixtureResetEvidence> const& evidence) noexcept {
    if(history.state!=DiagnosticPresentationState::current||!history.snapshot.evaluated_at||
       !evidence||evidence->ambiguous||!evidence->session||
       evidence->session!=history.snapshot.session||evidence->captured_at>*history.snapshot.evaluated_at)
        return {};
    switch(evidence->reason){
    case FixtureReset::power_on:case FixtureReset::software_reset:case FixtureReset::watchdog:break;
    default:return {};
    }
    const auto age=*history.snapshot.evaluated_at-evidence->captured_at;
    if(age>diagnostic_fixture_max_age)return {};
    return {evidence->reason,age};
}
struct DiagnosticRamView {
    DiagnosticPresentationState state{};
    std::size_t free_bytes{},allocated_bytes{},largest_free_block{},minimum_free_bytes{};
    std::uint64_t age_us{};
};
// Same contract as selected boot sampler: global internal 8-bit heap;
// overlapping DMA subset is not additive. Fixture input is NOT device RAM.
[[nodiscard]] constexpr DiagnosticRamView present_diagnostic_ram(
    std::optional<ResourceSample> const& sample,std::optional<std::uint64_t> now_us) noexcept {
    using S=DiagnosticPresentationState;
    if(!sample||!now_us)return {};
    auto const& r=*sample;
    if(r.status!=ResourceSampleStatus::sampled)return {};
    if(r.ended_us<r.began_us||*now_us<r.ended_us||
       r.ended_us-r.began_us>diagnostic_ram_max_age_us||
       r.minimum_free_bytes>r.free_bytes||r.largest_free_block>r.free_bytes||
       r.free_bytes>diagnostic_wire_max||r.allocated_bytes>diagnostic_wire_max-r.free_bytes)
        return {S::invalid};
    const auto age=*now_us-r.ended_us;
    if(age>diagnostic_ram_max_age_us)return {S::stale};
    return {S::current,r.free_bytes,r.allocated_bytes,r.largest_free_block,r.minimum_free_bytes,age};
}
struct DiagnosticFlashView {
    DiagnosticPresentationState state{};
    std::uint64_t image_bytes{},slot_bytes{},remaining_bytes{};
};
// Static generated table fixture, NOT free flash on installed hardware.
[[nodiscard]] constexpr DiagnosticFlashView present_diagnostic_flash(
    std::optional<std::uint64_t> image,std::optional<std::uint64_t> slot) noexcept {
    using S=DiagnosticPresentationState;
    if(!image&&!slot)return {};
    if(!image||!slot||!*image||!*slot||*image>*slot||*slot>diagnostic_wire_max)return {S::invalid};
    return {S::current,*image,*slot,*slot-*image};
}
[[nodiscard]] constexpr char const* diagnostic_state(DiagnosticPresentationState v) noexcept {
    switch(v){
    case DiagnosticPresentationState::current:return "current";
    case DiagnosticPresentationState::stale:return "stale";
    case DiagnosticPresentationState::invalid:return "invalid";
    default:return "unavailable";
    }
}
[[nodiscard]] constexpr char const* diagnostic_signal(DiagnosticSignal v) noexcept {
    switch(v){
    case DiagnosticSignal::startup:return "startup";
    case DiagnosticSignal::stop_observed:return "stop_observed";
    case DiagnosticSignal::fault_observed:return "fault_observed";
    case DiagnosticSignal::gate_denied:return "gate_denied";
    case DiagnosticSignal::storage_uncertain:return "storage_uncertain";
    default:return "unknown";
    }
}
[[nodiscard]] constexpr char const* fixture_reset(FixtureReset v) noexcept {
    switch(v){
    case FixtureReset::power_on:return "power_on";
    case FixtureReset::software_reset:return "software_reset";
    case FixtureReset::watchdog:return "watchdog";
    default:return "unavailable";
    }
}
[[noreturn]] void product_diagnostics_fixture();
}
