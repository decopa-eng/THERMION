#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace thm {
inline constexpr std::size_t task_sample_capacity=16;
enum class TaskSampleStatus : std::uint8_t { unavailable, invalid_request, invalid_clock, too_slow, invalid_roster, sampled };
struct TaskCounter { std::uint64_t run_us{}; std::uint32_t id{}; };
struct TaskSnapshot {
    std::uint64_t boot_tag{},began_us{},ended_us{},total_us{};
    std::array<TaskCounter,task_sample_capacity> tasks{};
    std::size_t count{};
    TaskSampleStatus status{TaskSampleStatus::unavailable};
};
enum class TaskDeltaStatus : std::uint8_t { invalid, roster_changed, counter_regressed, accounting_gap, measured };
struct TaskDelta {
    TaskDeltaStatus status{TaskDeltaStatus::invalid};
    std::uint64_t interval_us{},accounted_us{},unattributed_us{};
    std::array<TaskCounter,task_sample_capacity> tasks{};
    std::size_t count{};
};
// Debug profile only; scheduler suspension and stack scanning may be lengthy.
// No task handles/names escape. Caller supplies a unique boot identity and
// ensures stable task identity (no TCB number wrap/reuse). No control authority.
[[nodiscard]] TaskSampleStatus sample_task_counters(TaskSnapshot& out,
    std::uint64_t boot_tag,std::uint64_t max_elapsed_us) noexcept;
// Compare complete snapshots from same boot and unchanged roster. Runtime
// counters are scheduler accounting, not exact CPU cycles or ISR attribution.
// In-flight task time can shift between intervals: do not clamp over-accounting.
[[nodiscard]] TaskDeltaStatus compare_task_counters(TaskSnapshot const& before,
    TaskSnapshot const& after,TaskDelta& out) noexcept;
}
