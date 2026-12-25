#include "sdk_resource_session.hpp"
#if defined(THM_TASK_STATS)
#include "esp_timer.h"
#endif
namespace thm {
#if defined(THM_TASK_STATS)
ResourcePhaseStamp SdkResourceCaptureSession::phase(void* context) noexcept {
    auto& self=*static_cast<SdkResourceCaptureSession*>(context);
    if(self.tracker_.terminal())return {};
    if(!self.source_.reconcile(self.source_.context,self.tracker_)){
        self.tracker_.lose();return {};
    }
    if(self.tracker_.terminal())return {};
    auto const now=esp_timer_get_time();
    if(now<0){self.tracker_.lose();return {};}
    auto const stamp=self.tracker_.stamp(static_cast<std::uint64_t>(now));
    if(stamp.valid)self.anchor_=stamp.observed_us;
    return stamp;
}
HeapPairStatus SdkResourceCaptureSession::heap(void* context,HeapPairSample& out,std::uint64_t budget) noexcept {
    auto& self=*static_cast<SdkResourceCaptureSession*>(context);
    return sample_internal_heap_pair_since(out,self.anchor_,budget);
}
TaskSampleStatus SdkResourceCaptureSession::task(void* context,TaskSnapshot& out,std::uint64_t boot,std::uint64_t budget) noexcept {
    auto& self=*static_cast<SdkResourceCaptureSession*>(context);
    return self.sampler_.sample_since(out,boot,self.anchor_,budget);
}
#endif
CaptureAttemptStatus SdkResourceCaptureSession::capture(ResourceCapture& out,ResourceCapturePolicy policy) noexcept {
#if defined(THM_TASK_STATS)
    if(source_.reconcile)return coordinator_.capture(out,policy,{this,phase,heap,task});
#endif
    return coordinator_.capture(out,policy,{});
}
}
