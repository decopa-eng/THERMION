#pragma once
#include "sdk_resource_sample.hpp"
#include "sdk_task_sample.hpp"
namespace thm {
// External serialized diagnostic phase producer; never a lifecycle command.
// Every transition, invalidation or loss must advance the epoch (no reuse).
// Boot identity and phase observation authenticity are external prerequisites.
enum class ResourcePhase : std::uint8_t {
    pre_init, prepared, started, connected, loaded, stopped
};
struct ResourcePhaseStamp {
    std::uint64_t boot_tag{},epoch{},observed_us{};
    ResourcePhase phase{ResourcePhase::pre_init};
    bool valid{};
};
struct ResourceCapture {
    ResourcePhaseStamp before{},after{};
    std::uint64_t sequence{};
    HeapPairSample heap{};
    TaskSnapshot task{};
};
struct ResourceCapturePolicy {
    std::uint64_t max_capture_us{},max_interval_us{};
};
enum class CaptureStatus : std::uint8_t {
    invalid, phase_changed, clock_invalid, too_slow, valid
};
enum class ResourceIntervalStatus : std::uint8_t {
    invalid, phase_changed, discontinuity, clock_invalid, too_slow,
    task_rejected, measured
};
// Heap results retain separate capability and timestamp semantics. Never
// sum overlapping pools or use difference in minima as interval peak RAM.
struct ResourceInterval {
    ResourceIntervalStatus status{ResourceIntervalStatus::invalid};
    TaskDeltaStatus task_status{TaskDeltaStatus::invalid};
    TaskDelta task{};
};
// Accept only fully bracketed, sequential heap -> DMA -> task observations.
// This is historical correlation, not a lease, atomic snapshot, or proof
// that a producer actually reported every transition.
[[nodiscard]] CaptureStatus validate_resource_capture(ResourceCapture const& capture,
    ResourceCapturePolicy policy) noexcept;
// Compare adjacent captures in the same phase epoch. Rejected intervals
// contain no task metrics; heap values remain in the original captures.
// No SDK calls, heap allocation, scheduling, or control authority.
[[nodiscard]] ResourceIntervalStatus compare_resource_captures(ResourceCapture const& first,
    ResourceCapture const& second,ResourceCapturePolicy policy,ResourceInterval& out) noexcept;
}
