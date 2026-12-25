#include "sdk_resource_correlation.hpp"
namespace thm {
namespace {
bool valid_phase(ResourcePhaseStamp const& s) noexcept {
    return s.valid&&s.boot_tag&&s.epoch&&
        static_cast<unsigned>(s.phase)<=static_cast<unsigned>(ResourcePhase::stopped);
}
bool same_phase(ResourcePhaseStamp const& a,ResourcePhaseStamp const& b) noexcept {
    return a.boot_tag==b.boot_tag&&a.epoch==b.epoch&&a.phase==b.phase;
}
bool valid_heap(ResourceSample const& s) noexcept {
    return s.status==ResourceSampleStatus::sampled&&
        s.minimum_free_bytes<=s.free_bytes&&s.largest_free_block<=s.free_bytes;
}
bool valid_task(TaskSnapshot const& s) noexcept {
    if(s.status!=TaskSampleStatus::sampled||!s.count||s.count>s.tasks.size())return false;
    for(std::size_t i=0;i<s.count;++i){
        if(!s.tasks[i].id||s.tasks[i].run_us>s.total_us)return false;
        for(std::size_t j=0;j<i;++j)if(s.tasks[i].id==s.tasks[j].id)return false;
    }
    return true;
}
}
CaptureStatus validate_resource_capture(ResourceCapture const& c,ResourceCapturePolicy p) noexcept {
    if(!p.max_capture_us||!p.max_interval_us||!c.sequence||
       !valid_phase(c.before)||!valid_phase(c.after)||
       c.heap.status!=HeapPairStatus::sampled||c.heap.detail!=ResourceSampleStatus::sampled||
       !valid_heap(c.heap.internal)||!valid_heap(c.heap.dma)||!valid_task(c.task))
        return CaptureStatus::invalid;
    if(!same_phase(c.before,c.after)||c.task.boot_tag!=c.before.boot_tag)
        return CaptureStatus::phase_changed;
    // Require full ordering before subtracting; gaps count in the budget.
    if(c.before.observed_us>c.heap.internal.began_us||
       c.heap.internal.began_us>c.heap.internal.ended_us||
       c.heap.internal.ended_us>c.heap.dma.began_us||
       c.heap.dma.began_us>c.heap.dma.ended_us||
       c.heap.dma.ended_us>c.task.began_us||
       c.task.began_us>c.task.total_us||c.task.total_us>c.task.ended_us||
       c.task.ended_us>c.after.observed_us)
        return CaptureStatus::clock_invalid;
    if(c.after.observed_us-c.before.observed_us>p.max_capture_us)
        return CaptureStatus::too_slow;
    return CaptureStatus::valid;
}
ResourceIntervalStatus compare_resource_captures(ResourceCapture const& a,
    ResourceCapture const& b,ResourceCapturePolicy p,ResourceInterval& out) noexcept {
    out={};
    if(validate_resource_capture(a,p)!=CaptureStatus::valid||
       validate_resource_capture(b,p)!=CaptureStatus::valid)return out.status;
    if(!same_phase(a.after,b.before))return out.status=ResourceIntervalStatus::phase_changed;
    // Subtraction after strict comparison avoids wrap and accidental reuse.
    if(b.sequence<=a.sequence||b.sequence-a.sequence!=1)
        return out.status=ResourceIntervalStatus::discontinuity;
    if(b.before.observed_us<a.after.observed_us)
        return out.status=ResourceIntervalStatus::clock_invalid;
    if(b.after.observed_us-a.before.observed_us>p.max_interval_us)
        return out.status=ResourceIntervalStatus::too_slow;
    out.task_status=compare_task_counters(a.task,b.task,out.task);
    if(out.task_status!=TaskDeltaStatus::measured)
        return out.status=ResourceIntervalStatus::task_rejected;
    return out.status=ResourceIntervalStatus::measured;
}
}
