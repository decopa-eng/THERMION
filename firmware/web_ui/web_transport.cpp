#include "web_transport.hpp"
namespace thm {
WebPreviewTransport::WebPreviewTransport(WebTransportPort port,WebPreviewPlan const& plan,
    WebTransferObservation const& initial,WebTransferBudget budget) noexcept
    : port_(port),plan_(plan),scope_(initial.scope),budget_(budget),
      start_(initial.now),last_(initial.now) {
    if(!scope_.connection||!scope_.request||!port_.headers||!port_.body||!port_.close){
        end_=WebLifecycleEnd::faulted;return;
    }
    cleanup_=WebCleanup::pending;
    if(!budget_.lifetime||!budget_.idle){finish(WebLifecycleEnd::faulted);return;}
    if(initial.admission!=WebAdmission::admitted)finish(WebLifecycleEnd::cancelled);
}
WebPreviewTransport::~WebPreviewTransport() noexcept {
    if(end_==WebLifecycleEnd::none)finish(WebLifecycleEnd::cancelled);
}
void WebPreviewTransport::finish(WebLifecycleEnd end) noexcept {
    if(end_!=WebLifecycleEnd::none)return;
    end_=end;
    if(lifecycle_&&end!=WebLifecycleEnd::complete)lifecycle_->cancel(scope_);
    if(cleanup_==WebCleanup::pending){
        auto const disposition=end==WebLifecycleEnd::complete?WebClose::completed:WebClose::aborted;
        cleanup_=port_.close(port_.context,scope_,disposition)?WebCleanup::released:WebCleanup::failed;
    }
}
bool WebPreviewTransport::validate(WebTransferObservation const& o) noexcept {
    if(o.scope!=scope_||end_!=WebLifecycleEnd::none)return false;
    if(o.admission!=WebAdmission::admitted){finish(WebLifecycleEnd::cancelled);return false;}
    if(o.now<last_){finish(WebLifecycleEnd::faulted);return false;}
    last_=o.now;
    if(lifecycle_){
        if(!lifecycle_->poll(o)){finish(lifecycle_->end());return false;}
    }else{
        if(o.now-start_>=budget_.lifetime){finish(WebLifecycleEnd::lifetime_expired);return false;}
        if(o.now-start_>=budget_.idle){finish(WebLifecycleEnd::idle_expired);return false;}
    }
    return true;
}
WebStep WebPreviewTransport::step(WebTransferObservation const& o) noexcept {
    if(o.scope!=scope_||end_!=WebLifecycleEnd::none)return WebStep::ignored;
    if(!validate(o))return WebStep::terminal;
    if(!lifecycle_){
        auto const result=port_.headers(port_.context,scope_,plan_);
        if(result==WebIo::blocked)return WebStep::blocked;
        if(result!=WebIo::committed){finish(WebLifecycleEnd::faulted);return WebStep::terminal;}
        // Header waiting consumes the original budgets, not a new lifetime.
        lifecycle_.emplace(plan_,WebHeaderCommit::confirmed,
            WebTransferObservation{scope_,start_,o.admission},budget_);
        if(lifecycle_->end()!=WebLifecycleEnd::none){
            finish(lifecycle_->end());return WebStep::terminal;
        }
        return WebStep::progressed;
    }
    auto const offered=lifecycle_->offer(o,512);
    if(offered.scope!=scope_||offered.offer.bytes.empty()){
        finish(WebLifecycleEnd::faulted);return WebStep::terminal;
    }
    auto const result=port_.body(port_.context,scope_,offered.offer.bytes);
    bool const blocked=result.result==WebIo::blocked&&result.bytes==0;
    bool const committed=result.result==WebIo::committed&&result.bytes>0&&
        result.bytes<=offered.offer.bytes.size();
    if(!blocked&&!committed){finish(WebLifecycleEnd::faulted);return WebStep::terminal;}
    if(!lifecycle_->acknowledge(o,offered.offer.ticket,result.bytes)){
        finish(WebLifecycleEnd::faulted);return WebStep::terminal;
    }
    if(lifecycle_->end()!=WebLifecycleEnd::none){
        finish(lifecycle_->end());return WebStep::terminal;
    }
    return blocked?WebStep::blocked:WebStep::progressed;
}
void WebPreviewTransport::cancel(WebTransferScope scope) noexcept {
    if(scope==scope_)finish(WebLifecycleEnd::cancelled);
}
}
