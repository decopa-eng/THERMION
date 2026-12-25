#pragma once
#include "sdk_resource_correlation.hpp"
namespace thm {
// One serialized diagnostic observation stream, not a network controller.
// Caller must report every phase change and producer loss; source sequence
// is consecutive even for repeated same-phase observations. No automatic
// recovery after ambiguity. Boot tag is supplied by the qualified owner.
class ResourcePhaseTracker final {
    std::uint64_t boot_{},epoch_{},source_{},last_{};
    ResourcePhase phase_{ResourcePhase::pre_init};
    bool terminal_{};
    void fail() noexcept;
public:
    explicit ResourcePhaseTracker(std::uint64_t boot_tag) noexcept:boot_(boot_tag),terminal_(!boot_tag){}
    ResourcePhaseTracker(ResourcePhaseTracker const&)=delete;
    ResourcePhaseTracker& operator=(ResourcePhaseTracker const&)=delete;
    [[nodiscard]] bool observe(ResourcePhase phase,std::uint64_t source_sequence,std::uint64_t now) noexcept;
    void lose() noexcept {fail();}
    [[nodiscard]] bool terminal() const noexcept {return terminal_;}
    [[nodiscard]] ResourcePhaseStamp stamp(std::uint64_t now) noexcept;
};
// All callbacks are synchronous and serialized, non-reentrant. Phase
// callback must reconcile producer events/loss before returning a fresh
// observation in the same monotonic clock domain as heap/task samplers.
// It may use the tracker above, but no actual SDK producer is bound here.
struct ResourceCapturePort {
    void* context{};
    ResourcePhaseStamp (*phase)(void*) noexcept{};
    HeapPairStatus (*heap)(void*,HeapPairSample&,std::uint64_t) noexcept{};
    TaskSampleStatus (*task)(void*,TaskSnapshot&,std::uint64_t,std::uint64_t) noexcept{};
};
enum class CaptureAttemptStatus : std::uint8_t {
    invalid_request, exhausted, phase_invalid, phase_changed, clock_invalid,
    too_slow, heap_failed, task_failed, invalid_record, captured
};
// Every attempt consumes one sequence, including failure. No retained
// capture buffers or scheduling authority; failed output is empty.
// Diagnostic owner only, outside active deadline-critical operation.
class ResourceCaptureCoordinator final {
    std::uint64_t boot_{},sequence_{},last_{};
public:
    explicit ResourceCaptureCoordinator(std::uint64_t boot_tag) noexcept:boot_(boot_tag){}
    ResourceCaptureCoordinator(ResourceCaptureCoordinator const&)=delete;
    ResourceCaptureCoordinator& operator=(ResourceCaptureCoordinator const&)=delete;
    [[nodiscard]] CaptureAttemptStatus capture(ResourceCapture& out,
        ResourceCapturePolicy policy,ResourceCapturePort port) noexcept;
};
}
