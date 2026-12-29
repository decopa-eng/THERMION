#include "linux_web_preview.hpp"
#include "local_stream.hpp"
#include <cerrno>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>
namespace thm::qualification {
bool LinuxWebPreview::within(std::optional<candidate::NetworkTick> tick,
    candidate::NetworkTick floor) const noexcept {
    return tick&&*tick>=floor&&*tick-start_<budget_.lifetime&&*tick-progress_<budget_.idle;
}
std::optional<candidate::NetworkTick> LinuxWebPreview::sample() noexcept {
    if(fd_<0||!admission_.check)return {};
    // Both clock samples surround the live admission callback. Never extend
    // the original lifetime or credit a positive write across a cutoff.
    const auto before=platform_monotonic_tick();
    if(!within(before,last_)||!admission_.check(admission_.context))return {};
    const auto after=platform_monotonic_tick();
    if(!within(after,*before))return {};
    last_=*after;
    if(progress_pending_){progress_=last_;progress_pending_=false;}
    return after;
}
bool LinuxWebPreview::valid_now(void* context,WebTransferScope scope) noexcept {
    auto& self=*static_cast<LinuxWebPreview*>(context);
    return scope==self.scope_&&self.sample().has_value();
}
WebRawWrite LinuxWebPreview::send(void* context,WebTransferScope scope,
    std::span<std::byte const> bytes) noexcept {
    auto& self=*static_cast<LinuxWebPreview*>(context);
    if(scope!=self.scope_||self.fd_<0||bytes.empty()||bytes.size()>512)return {};
    // Exactly one nonblocking POSIX send. No wait, retry, send loop, or
    // SIGPIPE. Only a definite EAGAIN/EWOULDBLOCK is zero-byte backpressure.
    const auto result=::send(self.fd_,bytes.data(),bytes.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
    if(result>0&&static_cast<std::size_t>(result)<=bytes.size()){
        self.progress_pending_=true; // credited only after the bridge's fresh guard
        return {WebRawOutcome::accepted,static_cast<std::size_t>(result)};
    }
    if(result<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return {WebRawOutcome::no_progress,0};
    return {};
}
WebProviderRelease LinuxWebPreview::release() noexcept {
    const int fd=std::exchange(fd_,-1);
    if(fd<0)return WebProviderRelease::failed;
    // The sole owner relinquishes its descriptor before one synchronous
    // close. Never retry, even on error; no lookup by a reusable fd.
    return ::close(fd)==0?WebProviderRelease::confirmed:WebProviderRelease::failed;
}
WebProviderRelease LinuxWebPreview::close(void* context,WebTransferScope scope,WebClose) noexcept {
    auto& self=*static_cast<LinuxWebPreview*>(context);
    return scope==self.scope_?self.release():WebProviderRelease::failed;
}
LinuxWebPreview::LinuxWebPreview(int& fd,WebTransferScope scope,WebTransferBudget budget,
    WebPreviewPlan const& plan,LinuxPreviewAdmission admission) noexcept
    :fd_(std::exchange(fd,-1)),scope_(scope),budget_(budget),admission_(admission) {
    const auto now=platform_monotonic_tick();
    int protocol{};socklen_t length=sizeof(protocol);
    if(now&&scope_.connection&&scope_.request&&budget_.lifetime&&budget_.idle&&
       plan.status()==200&&fd_>=0&&detail::local_stream(fd_)&&
       ::getsockopt(fd_,SOL_SOCKET,SO_PROTOCOL,&protocol,&length)==0&&
       length==sizeof(protocol)&&protocol==IPPROTO_TCP){
        start_=last_=progress_=*now;
        if(sample()){
            provider_.emplace(WebRawProvider{this,valid_now,send,close},scope_);
            transport_.emplace(provider_->bind(),plan,
                WebTransferObservation{scope_,start_,WebAdmission::admitted},budget_);
            return;
        }
    }
    if(fd_>=0)unbound_cleanup_=release()==WebProviderRelease::confirmed?
        WebCleanup::released:WebCleanup::failed;
}
LinuxWebPreview::~LinuxWebPreview() noexcept {
    transport_.reset(); // bound owner closes before the provider is destroyed
    if(fd_>=0)(void)release();
}
WebStep LinuxWebPreview::step(WebTransferScope scope) noexcept {
    if(!transport_||scope!=scope_||transport_->end()!=WebLifecycleEnd::none)
        return WebStep::ignored;
    const auto now=sample();
    if(!now){transport_->cancel(scope_);return WebStep::terminal;}
    return transport_->step({scope_,*now,WebAdmission::admitted});
}
void LinuxWebPreview::cancel(WebTransferScope scope) noexcept {
    if(transport_&&scope==scope_)transport_->cancel(scope_);
}
}
