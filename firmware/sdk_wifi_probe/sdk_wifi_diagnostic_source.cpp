#include "sdk_wifi_diagnostic_source.hpp"
#include "esp_timer.h"
namespace thm {
WifiDiagnosticCheckpoint SdkWifiDiagnosticSource::current() noexcept {
    using C=WifiDiagnosticCheckpoint;
    auto const checkpoint=wifi_.diagnostic_checkpoint();
    if(checkpoint==C::pre_init)return boot_.result()==WifiBootResult::fresh?checkpoint:C::unavailable;
    if(checkpoint==C::prepared||checkpoint==C::start_observed)
        return boot_.result()==WifiBootResult::prepared&&!boot_.available()?checkpoint:C::unavailable;
    return C::unavailable;
}
bool SdkWifiDiagnosticSource::record_boundary() noexcept {
    if(lost_||!qualified_||!qualified_(context_)||recorded_>=times_.size())return reject();
    auto const checkpoint=current();
    // Only the next exact stable boundary. No latest-only catch-up.
    if(static_cast<unsigned>(checkpoint)!=static_cast<unsigned>(recorded_)+1U)return reject();
    auto const now=esp_timer_get_time();
    if(now<0||(recorded_&&static_cast<std::uint64_t>(now)<times_[recorded_-1U]))return reject();
    times_[recorded_++]=static_cast<std::uint64_t>(now);
    return true;
}
bool SdkWifiDiagnosticSource::reconcile(void* context,ResourcePhaseTracker& tracker) noexcept {
    auto& self=*static_cast<SdkWifiDiagnosticSource*>(context);
    if(self.lost_||tracker.terminal()||!self.recorded_||
       (self.consumer_&&self.consumer_!=&tracker)||!self.qualified_||
       !self.qualified_(self.context_))return self.reject();
    self.consumer_=&tracker;
    if(static_cast<unsigned>(self.current())!=self.recorded_)return self.reject();
    constexpr ResourcePhase phases[]{ResourcePhase::pre_init,ResourcePhase::prepared,ResourcePhase::started};
    while(self.published_<self.recorded_){
        auto const i=self.published_;
        if(!tracker.observe(phases[i],static_cast<std::uint64_t>(i)+1U,self.times_[i]))return self.reject();
        ++self.published_;
    }
    return true;
}
}
