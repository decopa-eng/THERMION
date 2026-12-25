#include "web_lifecycle.hpp"
namespace thm {
WebPreviewLifecycle::WebPreviewLifecycle(WebPreviewPlan const& plan,WebHeaderCommit headers,
    WebTransferObservation const& initial,WebTransferBudget budget) noexcept
    : transfer_(plan,headers,initial.admission),scope_(initial.scope),budget_(budget),
      start_(initial.now),last_(initial.now),progress_(initial.now) {
    if(!scope_.connection||!scope_.request||!budget_.lifetime||!budget_.idle){
        finish(WebLifecycleEnd::faulted);return;
    }
    reconcile();
}
void WebPreviewLifecycle::finish(WebLifecycleEnd reason) noexcept {
    if(end_==WebLifecycleEnd::none){transfer_.cancel();end_=reason;}
}
void WebPreviewLifecycle::reconcile() noexcept {
    if(end_!=WebLifecycleEnd::none)return;
    switch(transfer_.phase()){
    case WebTransferPhase::complete:end_=WebLifecycleEnd::complete;break;
    case WebTransferPhase::cancelled:end_=WebLifecycleEnd::cancelled;break;
    case WebTransferPhase::faulted:end_=WebLifecycleEnd::faulted;break;
    default:break;
    }
}
bool WebPreviewLifecycle::validate(WebTransferObservation const& o) noexcept {
    if(o.scope!=scope_||end_!=WebLifecycleEnd::none)return false;
    if(o.admission!=WebAdmission::admitted){finish(WebLifecycleEnd::cancelled);return false;}
    if(o.now<last_){finish(WebLifecycleEnd::faulted);return false;}
    last_=o.now;
    // Subtraction after monotonicity validation avoids deadline overflow.
    if(o.now-start_>=budget_.lifetime){finish(WebLifecycleEnd::lifetime_expired);return false;}
    if(o.now-progress_>=budget_.idle){finish(WebLifecycleEnd::idle_expired);return false;}
    return true;
}
bool WebPreviewLifecycle::poll(WebTransferObservation const& o) noexcept {
    return validate(o);
}
WebScopedOffer WebPreviewLifecycle::offer(WebTransferObservation const& o,std::size_t requested) noexcept {
    if(!validate(o))return {};
    auto const result=transfer_.offer(o.admission,requested);
    reconcile();
    return result.bytes.empty()?WebScopedOffer{}:WebScopedOffer{scope_,result};
}
bool WebPreviewLifecycle::acknowledge(WebTransferObservation const& o,std::uint32_t ticket,
                                    std::size_t written) noexcept {
    if(!validate(o))return false;
    bool const ok=transfer_.acknowledge(o.admission,ticket,written);
    if(ok&&written)progress_=o.now;
    reconcile();
    return ok;
}
void WebPreviewLifecycle::cancel(WebTransferScope scope) noexcept {
    if(scope==scope_)finish(WebLifecycleEnd::cancelled);
}
}
