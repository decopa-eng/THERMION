#include "linux_web_preview.hpp"
#include "local_stream.hpp"
#include <cerrno>
#include <arpa/inet.h>
#include <fcntl.h>
#include <limits>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>
namespace thm::qualification {
namespace {
// One zero-time POSIX observation. Readiness only shortens a wait; it
// conveys neither admission nor a successful operation. Error/hangup
// events likewise prompt the existing guarded terminal path. Failure to
// obtain a hint falls back to the original finite wake.
bool socket_ready_hint(int fd,short events) noexcept {
    if(fd<0)return false;
    pollfd descriptor{fd,events,0};
    return ::poll(&descriptor,1,0)>0&&descriptor.revents!=0;
}
}
std::optional<WebTransferScope> LinuxPreviewScopeAuthority::issue() noexcept {
    if(high_water_==std::numeric_limits<std::uint64_t>::max())return {};
    ++high_water_;
    return WebTransferScope{high_water_,high_water_};
}
LinuxPreviewAccepted::~LinuxPreviewAccepted() noexcept {
    const auto fd=std::exchange(fd_,-1);
    if(fd>=0)(void)::close(fd);
}
LinuxPreviewAccepted::LinuxPreviewAccepted(LinuxPreviewAccepted&& other) noexcept
    :fd_(std::exchange(other.fd_,-1)),accepted_at_(other.accepted_at_),observed_at_(other.observed_at_),scope_(other.scope_){}
LinuxPreviewAcceptResult LinuxPreviewAccepted::accept_once(int listener, LinuxPreviewScopeAuthority& authority) noexcept {
    sockaddr_in addr{};socklen_t address_length=sizeof(addr);
    int protocol{},accepting{};socklen_t plen=sizeof(protocol),alen=sizeof(accepting);
    const auto flags=::fcntl(listener,F_GETFL);
    // accept4's flags apply to the returned socket, not the listener.
    // Under the serialized owner contract, refusing a blocking listener
    // is necessary even when there might be a pending connection.
    if(flags<0||!(flags&O_NONBLOCK)||
       ::getsockopt(listener,SOL_SOCKET,SO_ACCEPTCONN,&accepting,&alen)!=0||
       alen!=sizeof(accepting)||accepting!=1||
       ::getsockopt(listener,SOL_SOCKET,SO_PROTOCOL,&protocol,&plen)!=0||
       plen!=sizeof(protocol)||protocol!=IPPROTO_TCP||
       ::getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&address_length)!=0||
       address_length!=sizeof(addr)||addr.sin_family!=AF_INET||!addr.sin_port||
       ntohl(addr.sin_addr.s_addr)!=INADDR_LOOPBACK)return {LinuxPreviewAcceptState::faulted,{}};
    // Count the entire accepted descriptor transition, including the
    // accept and endpoint check. The witness cannot renew this epoch.
    const auto before=platform_monotonic_tick();
    if(!before)return {LinuxPreviewAcceptState::faulted,{}};
    const auto fd=::accept4(listener,nullptr,nullptr,SOCK_NONBLOCK|SOCK_CLOEXEC);
    if(fd<0){
        const auto result=errno;
        return {result==EAGAIN||result==EWOULDBLOCK||result==EINTR?
            LinuxPreviewAcceptState::waiting:LinuxPreviewAcceptState::faulted,{}};
    }
    LinuxPreviewAccepted accepted(fd,*before);
    if(!detail::local_stream(fd))return {LinuxPreviewAcceptState::faulted,{}};
    const auto after=platform_monotonic_tick();
    if(!after||*after<*before)return {LinuxPreviewAcceptState::faulted,{}};
    accepted.observed_at_=*after;
    const auto scope=authority.issue();
    if(!scope)return {LinuxPreviewAcceptState::exhausted,{}}; // accepted owner closes; never wrap/reuse a generation
    accepted.scope_=*scope;
    return {LinuxPreviewAcceptState::accepted,std::optional<LinuxPreviewAccepted>(std::move(accepted))};
}
LinuxPreviewListener::LinuxPreviewListener() noexcept {
    fd_=::socket(AF_INET,SOCK_STREAM|SOCK_NONBLOCK|SOCK_CLOEXEC,IPPROTO_TCP);
    if(fd_<0)return;
    cleanup_=WebCleanup::pending;
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    socklen_t length=sizeof(addr);
    if(::bind(fd_,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))||
       ::listen(fd_,1)||::getsockname(fd_,reinterpret_cast<sockaddr*>(&addr),&length)||
       length!=sizeof(addr)||addr.sin_family!=AF_INET||
       ntohl(addr.sin_addr.s_addr)!=INADDR_LOOPBACK||!addr.sin_port){
        close();return;
    }
    port_=ntohs(addr.sin_port);
}
LinuxPreviewListener::~LinuxPreviewListener() noexcept {close();}
WebCleanup LinuxPreviewListener::close() noexcept {
    port_=0;
    const auto fd=std::exchange(fd_,-1);
    if(fd>=0)cleanup_=::close(fd)==0?WebCleanup::released:WebCleanup::failed;
    return cleanup_;
}
bool LinuxPreviewListener::ready_hint() const noexcept {
    return valid()&&socket_ready_hint(fd_,POLLIN);
}
LinuxPreviewAcceptResult LinuxPreviewListener::accept_once(LinuxPreviewScopeAuthority& authority) noexcept {
    if(!valid())return {LinuxPreviewAcceptState::retired,{}};
    return LinuxPreviewAccepted::accept_once(fd_,authority);
}
bool LinuxWebPreview::within(std::optional<candidate::NetworkTick> tick,
    candidate::NetworkTick floor) const noexcept {
    return tick&&*tick>=floor&&*tick-start_<budget_.lifetime&&*tick-progress_<budget_.idle;
}
std::optional<candidate::NetworkTick> LinuxWebPreview::sample() noexcept {
    if(fd_<0||!admission_.check)return {};
    // Both clock samples surround the live admission callback. Never extend
    // the original lifetime or credit a positive write across a cutoff.
    const auto before=platform_monotonic_tick();
    if(!within(before,last_))return {};
    if(!admission_.check(admission_.context)){
        admission_denied_=true;return {};
    }
    const auto after=platform_monotonic_tick();
    if(!within(after,*before))return {};
    last_=*after;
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
    if(result>0&&static_cast<std::size_t>(result)<=bytes.size())
        return {WebRawOutcome::accepted,static_cast<std::size_t>(result)};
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
namespace {
// Prefix viability for the same canonical grammar. An impossible prefix
// cannot become valid at EOF, so release it immediately. A complete valid
// prefix is NOT permission to bind a response: EOF and exact plan still
// remain mandatory. One scan over at most request_limit bytes per read.
bool request_prefix_valid(std::string_view wire,std::size_t remaining) noexcept {
    constexpr std::string_view get="GET / HTTP/1.1\r\nHost: thermion.local\r\n";
    constexpr std::string_view head="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n";
    constexpr std::string_view empty="\r\n";
    constexpr std::string_view encoding="Accept-Encoding: ";
    constexpr std::string_view suffix="\r\n\r\n";
    // A prefix needs room for at least the remaining fixed syntax. This
    // is a lower bound, not authority to respond or a negotiation result.
    if(get.starts_with(wire))return remaining>=get.size()-wire.size()+empty.size();
    if(head.starts_with(wire))return remaining>=head.size()-wire.size()+empty.size();
    if(wire.starts_with(get))wire.remove_prefix(get.size());
    else if(wire.starts_with(head))wire.remove_prefix(head.size());
    else return false;
    if(empty.starts_with(wire))return remaining>=empty.size()-wire.size();
    if(encoding.starts_with(wire))return remaining>=encoding.size()-wire.size()+suffix.size();
    if(!wire.starts_with(encoding))return false;
    wire.remove_prefix(encoding.size());
    for(std::size_t n=0;n<wire.size();++n){
        const auto ch=static_cast<unsigned char>(wire[n]);
        if(ch=='\r'){
            const auto tail=wire.substr(n);
            return suffix.starts_with(tail)&&remaining>=suffix.size()-tail.size();
        }
        if(ch<0x20||ch>0x7e)return false;
    }
    return remaining>=suffix.size();
}
// Strict qualification profile, not a general HTTP parser. The entire
// EOF-framed envelope must match; no extra headers, body or pipelining.
std::optional<WebPreviewPlan> request_plan(std::string_view wire) noexcept {
    WebMethod method=WebMethod::invalid;
    if(wire.starts_with("GET ")){method=WebMethod::get;wire.remove_prefix(4);}
    else if(wire.starts_with("HEAD ")){method=WebMethod::head;wire.remove_prefix(5);}
    else return {};
    constexpr std::string_view prefix="/ HTTP/1.1\r\nHost: thermion.local\r\n";
    if(!wire.starts_with(prefix))return {};
    wire.remove_prefix(prefix.size());
    if(wire=="\r\n")
        return plan_web_preview({WebAdmission::admitted,method,WebRoute::preview,false,{}});
    constexpr std::string_view encoding="Accept-Encoding: ";
    if(!wire.starts_with(encoding)||!wire.ends_with("\r\n\r\n"))return {};
    wire.remove_prefix(encoding.size());wire.remove_suffix(4);
    // No control characters, obs-fold, extra lines or injected headers.
    for(char ch:wire)if(static_cast<unsigned char>(ch)<0x20||static_cast<unsigned char>(ch)>0x7e)return {};
    return plan_web_preview({WebAdmission::admitted,method,WebRoute::preview,true,wire});
}
}
bool LinuxWebPreview::initialize(candidate::NetworkTick origin,
    candidate::NetworkTick floor) noexcept {
    const auto now=platform_monotonic_tick();
    int protocol{};socklen_t length=sizeof(protocol);
    if(!now||!scope_.connection||!scope_.request||!budget_.lifetime||!budget_.idle||
       fd_<0||!detail::local_stream(fd_)||
       ::getsockopt(fd_,SOL_SOCKET,SO_PROTOCOL,&protocol,&length)!=0||
       length!=sizeof(protocol)||protocol!=IPPROTO_TCP)return false;
    if(floor<origin||*now<floor)return false;
    start_=progress_=origin;last_=*now;
    return sample().has_value();
}
void LinuxWebPreview::bind(WebPreviewPlan const& plan) noexcept {
    intake_=false;
    provider_.emplace(WebRawProvider{this,valid_now,send,close},scope_);
    transport_.emplace(provider_->bind(),plan,
        WebTransferObservation{scope_,start_,WebAdmission::admitted},budget_);
}
void LinuxWebPreview::retire(WebLifecycleEnd end) noexcept {
    intake_=false;unbound_end_=end;
    if(fd_>=0)unbound_cleanup_=release()==WebProviderRelease::confirmed?
        WebCleanup::released:WebCleanup::failed;
}
LinuxWebPreview::LinuxWebPreview(LinuxPreviewAccepted&& accepted,WebTransferBudget budget,
    LinuxPreviewAdmission admission) noexcept
    :fd_(std::exchange(accepted.fd_,-1)),scope_(accepted.scope_),budget_(budget),admission_(admission) {
    if(initialize(accepted.accepted_at_,accepted.observed_at_)){intake_=true;unbound_end_=WebLifecycleEnd::none;
        unbound_cleanup_=WebCleanup::pending;}
    else retire(WebLifecycleEnd::faulted);
}
WebStep LinuxWebPreview::receive() noexcept {
    // At most one nonblocking read per step. The EOF witness is mandatory
    // even after the header terminator, detecting delayed trailing bytes.
    const auto got=::recv(fd_,request_.data()+request_size_,
        request_.size()-request_size_,MSG_DONTWAIT);
    const int error=errno;
    if(!sample()){retire(WebLifecycleEnd::faulted);return WebStep::terminal;}
    if(got<0){
        if(error==EAGAIN||error==EWOULDBLOCK||error==EINTR)return WebStep::blocked;
        retire(WebLifecycleEnd::faulted);return WebStep::terminal;
    }
    if(got>0){
        request_size_+=static_cast<std::size_t>(got);
        if(request_size_<=request_limit){
            const std::string_view wire{request_.data(),request_size_};
            if(request_prefix_valid(wire,request_limit-request_size_)){
                // A completed rejected negotiation cannot become viable
                // with another byte. Still require EOF for a valid plan,
                // including an exact-limit request and its overflow probe.
                if(!wire.ends_with("\r\n\r\n"))return WebStep::progressed;
                const auto plan=request_plan(wire);
                if(plan&&plan->status()==200)return WebStep::progressed;
            }
        }
        retire(WebLifecycleEnd::faulted);return WebStep::terminal;
    }
    const auto plan=request_plan({request_.data(),request_size_});
    if(!plan||plan->status()!=200){retire(WebLifecycleEnd::faulted);return WebStep::terminal;}
    bind(*plan); // preserve original connection lifetime and idle origin
    return WebStep::progressed;
}
LinuxWebPreview::~LinuxWebPreview() noexcept {
    transport_.reset(); // bound owner closes before the provider is destroyed
    if(fd_>=0)(void)release();
}
WebStep LinuxWebPreview::step(WebTransferScope scope) noexcept {
    if(scope!=scope_||!ready()||end()!=WebLifecycleEnd::none)return WebStep::ignored;
    const auto now=sample();
    if(!now){
        if(intake_)retire(WebLifecycleEnd::faulted);
        else transport_->cancel(scope_);
        return WebStep::terminal;
    }
    if(intake_)return receive();
    const auto credited=transport_->acknowledged();
    const auto result=transport_->step({scope_,*now,WebAdmission::admitted});
    // Match the transport lifecycle's idle origin exactly: only a confirmed
    // positive body acknowledgement at this step's observation renews idle.
    // Header progress and a later callback clock must never extend that
    // budget. Guards during the write still use the prior idle origin.
    if(transport_->acknowledged()>credited)progress_=*now;
    return result;
}
bool LinuxWebPreview::retire_if_due() noexcept {
    if(!ready()||end()!=WebLifecycleEnd::none)return true;
    const auto now=platform_monotonic_tick();
    if(within(now,last_)){
        last_=*now; // observing time must never refresh idle or lifetime
        return false;
    }
    // Match the terminal semantics of a failed step-time sample, but do
    // not call step(): the priority owner precludes any request/response I/O.
    if(intake_)retire(WebLifecycleEnd::faulted);
    else transport_->cancel(scope_);
    return true;
}
bool LinuxWebPreview::ready_hint() const noexcept {
    return ready()&&socket_ready_hint(fd_,intake_?POLLIN:POLLOUT);
}
candidate::NetworkTick LinuxWebPreview::limit_wake(candidate::NetworkTick upper) const noexcept {
    // An overflowing deadline is beyond every representable finite wake;
    // the caller already supplied a representable polling bound.
    const auto life=platform_deadline(start_,budget_.lifetime);
    const auto idle=platform_deadline(progress_,budget_.idle);
    if(life&&*life<upper)upper=*life;
    if(idle&&*idle<upper)upper=*idle;
    return upper;
}
void LinuxWebPreview::cancel(WebTransferScope scope) noexcept {
    if(scope!=scope_)return;
    if(intake_)retire(WebLifecycleEnd::cancelled);
    else if(transport_)transport_->cancel(scope_);
}
bool LinuxPreviewService::admitted() const noexcept {
    return admission_.check&&admission_.check(admission_.context);
}
LinuxPreviewService::LinuxPreviewService(LinuxPreviewScopeAuthority& authority,
    WebTransferBudget budget,LinuxPreviewAdmission admission) noexcept
    :authority_(authority),budget_(budget),admission_(admission){
    // An exhausted serialized scope authority cannot ever admit another
    // connection. Do not open a listener which has no possible owner.
    if(authority_.high_water()==std::numeric_limits<std::uint64_t>::max()||
       !budget_.lifetime||!budget_.idle||!admitted()){faulted_=true;return;}
    listener_.emplace();
    if(!listener_->valid())faulted_=true;
}
LinuxPreviewService::~LinuxPreviewService() noexcept {(void)retire(false);}
LinuxPreviewServiceObservation LinuxPreviewService::finish_active() noexcept {
    LinuxPreviewServiceObservation result{LinuxPreviewServiceStep::finished,scope_,
        active_->end(),active_->cleanup(),active_->acknowledged()};
    active_.reset();scope_={};
    return result;
}
LinuxPreviewServiceObservation LinuxPreviewService::finish_checked_active() noexcept {
    const bool denied=active_->admission_denied_;
    auto result=finish_active();
    if(result.cleanup!=WebCleanup::released){
        (void)retire(true);result.step=LinuxPreviewServiceStep::faulted;
    }else if(denied){
        // An inner admission call can revoke after the service's first
        // check. Preserve the active receipt but retire the listener too.
        result.step=retire(false).step;
    }else if(authority_.high_water()==std::numeric_limits<std::uint64_t>::max()){
        // The last valid scope may finish normally. Preserve that receipt,
        // but leave no unusable listener waiting on a further peer.
        (void)retire(true);
        if(listener_->cleanup()!=WebCleanup::released)result.step=LinuxPreviewServiceStep::faulted;
    }
    return result;
}
LinuxPreviewServiceObservation LinuxPreviewService::retire(bool fault) noexcept {
    faulted_=faulted_||fault;
    if(listener_&&listener_->close()==WebCleanup::failed)faulted_=true;
    LinuxPreviewServiceObservation result{};
    if(active_){
        active_->cancel(scope_);
        result=finish_active();
        if(result.cleanup!=WebCleanup::released)faulted_=true;
    }
    result.step=faulted_?LinuxPreviewServiceStep::faulted:LinuxPreviewServiceStep::stopped;
    return result;
}
LinuxPreviewServiceObservation LinuxPreviewService::check_admission() noexcept {
    using Step=LinuxPreviewServiceStep;
    if(!open())return {faulted_?Step::faulted:Step::stopped};
    if(!active_&&authority_.high_water()==std::numeric_limits<std::uint64_t>::max())
        return retire(true);
    if(!admitted())return retire(false);
    return {Step::waiting};
}
LinuxPreviewServiceObservation LinuxPreviewService::priority_guard() noexcept {
    const auto guard=check_admission();
    if(guard.step!=LinuxPreviewServiceStep::waiting)return guard;
    if(active_&&active_->retire_if_due())return finish_checked_active();
    return guard;
}
LinuxPreviewServiceObservation LinuxPreviewService::advance() noexcept {
    using Step=LinuxPreviewServiceStep;
    const auto guard=check_admission();
    if(guard.step!=Step::waiting)return guard;
    if(active_){
        const auto step=active_->step(scope_);
        if(step==WebStep::terminal||!active_->ready())return finish_checked_active();
        if(step==WebStep::ignored)return retire(true);
        return {step==WebStep::progressed?Step::progressed:Step::waiting,scope_};
    }
    auto result=listener_->accept_once(authority_);
    if(result.state==LinuxPreviewAcceptState::waiting)return {Step::waiting};
    if(result.state!=LinuxPreviewAcceptState::accepted||!result.witness)return retire(true);
    scope_=result.witness->scope();
    active_.emplace(std::move(*result.witness),budget_,admission_);
    if(!active_->ready()){
        const bool denied=active_->admission_denied_;
        auto outcome=finish_checked_active();
        if(!denied){(void)retire(true);outcome.step=Step::faulted;}
        return outcome;
    }
    return {Step::accepted,scope_};
}
LinuxPreviewOwnerObservation LinuxPreviewOwnerRuntime::advance() noexcept {
    return handle(port_.dispatch?port_.dispatch(port_.context):LinuxPreviewOwnerTurn::retired);
}
LinuxPreviewOwnerObservation LinuxPreviewOwnerRuntime::wait_advance(candidate::NetworkTick poll) noexcept {
    if(!service_.open())return advance();
    const auto now=platform_monotonic_tick();
    const auto wake=platform_deadline(now,poll);
    if(!wake||!port_.wait_until){
        // Still dispatch trusted STOP/terminal work; never progress web with
        // an invalid waiting policy or without a bounded wait adapter.
        const auto turn=port_.dispatch?port_.dispatch(port_.context):LinuxPreviewOwnerTurn::retired;
        return {turn,service_.retire(true)};
    }
    // Known immediate retirement or descriptor readiness can shorten
    // the finite wait, without accepting/receiving/sending anything.
    // The trusted owner still dispatches first, even for an immediate wake.
    const auto upper=service_.wake_now_hint()?*now:service_.limit_wake(*wake);
    return handle(port_.wait_until(port_.context,upper));
}
LinuxPreviewOwnerObservation LinuxPreviewOwnerRuntime::handle(LinuxPreviewOwnerTurn turn) noexcept {
    switch(turn){
    case LinuxPreviewOwnerTurn::idle:return {turn,service_.advance()};
    case LinuxPreviewOwnerTurn::priority:return {turn,service_.priority_guard()};
    case LinuxPreviewOwnerTurn::stop:
    case LinuxPreviewOwnerTurn::retired:return {turn,service_.stop()};
    }
    return {LinuxPreviewOwnerTurn::retired,service_.stop()};
}
}
