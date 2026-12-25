#pragma once
#include "sdk_resource_capture.hpp"
#include "sdk_task_sampler.hpp"
namespace thm {
// One externally qualified source for the lifetime of the session.
// Reconcile all pending phase observations (original timestamps and source
// sequence) into the tracker, return false on ambiguity/loss. No latest-only
// substitution. Context lifetime and serialized access are caller-owned.
// Callback must not reenter the session or perform lifecycle operations.
struct DiagnosticPhaseSource {
    void* context{};
    bool (*reconcile)(void*,ResourcePhaseTracker&) noexcept{};
};
// Explicit isolated diagnostic owner. Keep outside measured task stack.
// No task creation, Wi-Fi command or physical control. Disabled unless the
// debug U64 ESP Timer statistics configuration is present.
class SdkResourceCaptureSession final {
    ResourcePhaseTracker tracker_;
    ResourceCaptureCoordinator coordinator_;
    SdkTaskSampler sampler_{};
    DiagnosticPhaseSource source_;
    std::uint64_t anchor_{};
#if defined(THM_TASK_STATS)
    static ResourcePhaseStamp phase(void*) noexcept;
    static HeapPairStatus heap(void*,HeapPairSample&,std::uint64_t) noexcept;
    static TaskSampleStatus task(void*,TaskSnapshot&,std::uint64_t,std::uint64_t) noexcept;
#endif
public:
    SdkResourceCaptureSession(std::uint64_t boot_tag,DiagnosticPhaseSource source) noexcept:
        tracker_(boot_tag),coordinator_(boot_tag),source_(source){}
    SdkResourceCaptureSession(SdkResourceCaptureSession const&)=delete;
    SdkResourceCaptureSession& operator=(SdkResourceCaptureSession const&)=delete;
    [[nodiscard]] CaptureAttemptStatus capture(ResourceCapture& out,ResourceCapturePolicy policy) noexcept;
};
}
