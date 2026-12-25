#include "sdk_resource_capture.hpp"
#include <limits>
namespace thm {
namespace {
constexpr auto max_id=std::numeric_limits<std::uint64_t>::max();
bool known(ResourcePhase p) noexcept {
    return static_cast<unsigned>(p)<=static_cast<unsigned>(ResourcePhase::stopped);
}
bool qualified(ResourcePhaseStamp const& s,std::uint64_t boot) noexcept {
    return s.valid&&s.boot_tag==boot&&s.epoch&&known(s.phase);
}
bool same(ResourcePhaseStamp const& a,ResourcePhaseStamp const& b) noexcept {
    return a.boot_tag==b.boot_tag&&a.epoch==b.epoch&&a.phase==b.phase;
}
bool heap_ok(ResourceSample const& s) noexcept {
    return s.status==ResourceSampleStatus::sampled&&s.minimum_free_bytes<=s.free_bytes&&
        s.largest_free_block<=s.free_bytes;
}
CaptureAttemptStatus reject(ResourceCapture& out,CaptureAttemptStatus status) noexcept {
    out={};return status;
}
}
void ResourcePhaseTracker::fail() noexcept {
    if(terminal_)return;
    if(epoch_!=max_id)++epoch_;
    terminal_=true;
}
bool ResourcePhaseTracker::observe(ResourcePhase phase,std::uint64_t seq,std::uint64_t now) noexcept {
    if(terminal_)return false;
    if(!known(phase)||now<last_||seq<=source_||seq-source_!=1||
       (!source_&&phase!=ResourcePhase::pre_init)){
        fail();return false;
    }
    if(source_&&phase!=phase_&&
       (phase_==ResourcePhase::stopped||
        (phase!=ResourcePhase::stopped&&static_cast<unsigned>(phase)!=static_cast<unsigned>(phase_)+1U))){
        fail();return false;
    }
    if(!source_||phase!=phase_){
        if(epoch_==max_id){fail();return false;}
        ++epoch_;
    }
    phase_=phase;source_=seq;last_=now;return true;
}
ResourcePhaseStamp ResourcePhaseTracker::stamp(std::uint64_t now) noexcept {
    if(now<last_)fail();
    else last_=now;
    return {boot_,epoch_,last_,phase_,!terminal_&&source_!=0};
}
CaptureAttemptStatus ResourceCaptureCoordinator::capture(ResourceCapture& out,
    ResourceCapturePolicy policy,ResourceCapturePort port) noexcept {
    out={};
    using S=CaptureAttemptStatus;
    if(sequence_==max_id)return S::exhausted;
    ++sequence_;
    if(!boot_||!policy.max_capture_us||!policy.max_interval_us||
       !port.phase||!port.heap||!port.task)return S::invalid_request;
    out.before=port.phase(port.context);
    if(!qualified(out.before,boot_))return reject(out,S::phase_invalid);
    if(out.before.observed_us<last_)return reject(out,S::clock_invalid);
    last_=out.before.observed_us;
    if(port.heap(port.context,out.heap,policy.max_capture_us)!=HeapPairStatus::sampled||
       out.heap.status!=HeapPairStatus::sampled||out.heap.detail!=ResourceSampleStatus::sampled||
       !heap_ok(out.heap.internal)||!heap_ok(out.heap.dma))return reject(out,S::heap_failed);
    auto const& a=out.heap.internal;auto const& b=out.heap.dma;
    if(a.began_us<last_||a.ended_us<a.began_us||b.began_us<a.ended_us||
       b.ended_us<b.began_us)return reject(out,S::clock_invalid);
    last_=b.ended_us;
    auto const middle=port.phase(port.context);
    if(!qualified(middle,boot_))return reject(out,S::phase_invalid);
    if(middle.observed_us<last_)return reject(out,S::clock_invalid);
    last_=middle.observed_us;
    if(!same(out.before,middle))return reject(out,S::phase_changed);
    auto const spent=last_-out.before.observed_us;
    if(spent>=policy.max_capture_us)return reject(out,S::too_slow);
    if(port.task(port.context,out.task,boot_,policy.max_capture_us-spent)!=TaskSampleStatus::sampled||
       out.task.status!=TaskSampleStatus::sampled)return reject(out,S::task_failed);
    if(out.task.began_us<last_||out.task.total_us<out.task.began_us||
       out.task.ended_us<out.task.total_us)return reject(out,S::clock_invalid);
    last_=out.task.ended_us;
    out.after=port.phase(port.context);
    if(!qualified(out.after,boot_))return reject(out,S::phase_invalid);
    if(out.after.observed_us<last_)return reject(out,S::clock_invalid);
    last_=out.after.observed_us;
    if(!same(out.before,out.after))return reject(out,S::phase_changed);
    out.sequence=sequence_;
    switch(validate_resource_capture(out,policy)){
    case CaptureStatus::valid:return S::captured;
    case CaptureStatus::too_slow:return reject(out,S::too_slow);
    case CaptureStatus::clock_invalid:return reject(out,S::clock_invalid);
    case CaptureStatus::phase_changed:return reject(out,S::phase_changed);
    default:return reject(out,S::invalid_record);
    }
}
}
