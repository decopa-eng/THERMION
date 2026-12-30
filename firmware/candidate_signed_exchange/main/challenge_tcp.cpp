#include "challenge_tcp.hpp"
#include "platform_clock.hpp"
#include <cerrno>
#include <fcntl.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
bool send_once(int fd,std::span<std::uint8_t const> data) noexcept {
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    constexpr int flags=MSG_DONTWAIT;
#else
    constexpr int flags=MSG_DONTWAIT|MSG_NOSIGNAL;
#endif
    auto n=send(fd,data.data(),data.size(),flags);
    return n>=0&&static_cast<std::size_t>(n)==data.size();
}
}
ChallengeTcp::~ChallengeTcp(){close_stream(last_);}
void ChallengeTcp::close_stream(std::optional<NetworkTick> now) noexcept {
    if(stream_.valid()&&client_&&client_->owns_pending(token_))(void)client_->cancel(now);
    stream_.reset();used_=0;token_={};deadline_=0;
}
bool ChallengeTcp::finish_close(std::optional<NetworkTick> now) noexcept {
    const auto cutoff=deadline_;
    close_stream(now);
    if(clock_mode_!=ChallengeClock::platform)return true;
    // close_stream clears the transaction. Compare after descriptor
    // invalidation with the captured original cutoff, without closing again.
    const auto fresh=platform_monotonic_tick();
    if(!now||!fresh||*fresh<*now){retired_=true;return false;}
    last_=fresh;
    return *fresh<cutoff;
}
bool ChallengeTcp::clock(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    if(!now||(last_&&*now<*last_)){
        retired_=true;close_stream(now);
        if(server_)(void)server_->tick(now);
        return false;
    }
    last_=now;return true;
}
bool ChallengeTcp::refresh_tick(std::optional<NetworkTick>& now) noexcept {
    if(clock_mode_!=ChallengeClock::platform)return true;
    const auto fresh=platform_monotonic_tick();
    // Do not tick the shared credential owner with an invalid or regressed
    // clock. Close using the last valid observation; the platform runtime
    // retires the endpoints on refusal without revoking shared authority.
    if(!now||!fresh||*fresh<*now){
        retired_=true;close_stream(now);return false;
    }
    now=fresh;last_=fresh;
    if(*fresh>=deadline_){close_stream(now);return false;}
    return true;
}
bool ChallengeTcp::take(OwnedStream&& incoming) noexcept {
    if(!incoming.valid())return false;
    stream_.fd_=incoming.fd_;incoming.fd_=-1;
    if(!detail::local_stream(stream_.fd_)){stream_.reset();return false;}
    return true;
}
bool ChallengeTcp::begin_client(OwnedStream&& incoming,ApiRequest req,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||!client_||stream_.valid())return false;
    Busy busy(busy_);
    if(!clock(now)||deadline<=*now||!take(static_cast<OwnedStream&&>(incoming)))return false;
    deadline_=deadline;
    // Transfer can cross an SDK boundary. Do not reserve/sign an already
    // expired operation, then recheck after the entropy/signing callbacks.
    if(!refresh_tick(now))return false;
    auto request=client_->begin(req,deadline,now);
    if(!request){close_stream(now);return false;}
    token_=req.token; // Bind cancellation and reply processing to this socket's operation.
    if(!refresh_tick(now))return false;
    const bool sent=send_once(stream_.fd_,*request);
    // A completed send may already be visible to the peer. Refuse locally
    // on expiry without initiating another explicit I/O operation.
    if(!refresh_tick(now))return false;
    if(!sent){close_stream(now);return false;}
    const bool half_closed=shutdown(stream_.fd_,SHUT_WR)==0;
    if(!refresh_tick(now))return false;
    if(!half_closed){close_stream(now);return false;}
    return true;
}
ConnectedClientStart ChallengeTcp::start_connected_client(LoopbackConnector& connector,ApiRequest request,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    using Start=ConnectedClientStart;
    if(busy_||!client_||stream_.valid())return Start::refused;
    if(!clock(now)||deadline<=*now){connector.cancel();return Start::refused;}
    const auto progress=connector.step(now);
    if(progress==LoopbackConnectProgress::refused){connector.cancel();return Start::refused;}
    // A readiness probe can consume either original budget. Observe the
    // same local epoch without polling again or reserving a request.
    if(clock_mode_==ChallengeClock::platform){
        const auto fresh=platform_monotonic_tick();
        if(!now||!fresh||*fresh<*now){retired_=true;connector.cancel();return Start::refused;}
        now=fresh;last_=fresh;
        if(*fresh>=deadline){connector.cancel();return Start::refused;}
        if(!connector.observe(fresh))return Start::refused;
    }
    if(progress==LoopbackConnectProgress::pending)return Start::pending;
    if(progress!=LoopbackConnectProgress::connected){connector.cancel();return Start::refused;}
    auto incoming=connector.take(now);
    if(!incoming){connector.cancel();return Start::refused;}
    // No provider callbacks occurred before ownership transfer. The normal
    // by-value begin path now reserves and signs the request, exactly once.
    return begin_client(static_cast<OwnedStream&&>(*incoming),request,deadline,now)?
        Start::started:Start::refused;
}
bool ChallengeTcp::begin_server(OwnedStream&& incoming,SessionToken token,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||!server_||stream_.valid())return false;
    Busy busy(busy_);
    if(!clock(now)||deadline<=*now||token.lane!=TransportLane::http||
       !token.network.link||!token.network.address||!token.session||!token.operation)return false;
    if(!server_->tick(now)||!take(static_cast<OwnedStream&&>(incoming)))return false;
    token_=token;deadline_=deadline;
    // The live authority callback and descriptor handoff may have
    // consumed the operation. Refuse and release before reporting an
    // active server transport, without dispatching the request.
    return refresh_tick(now);
}
ChallengeTcpResult ChallengeTcp::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!clock(now)||!stream_.valid())return {};
    if(server_&&!server_->tick(now)){close_stream(now);return {};}
    if(*now>=deadline_||(client_&&(!client_->owns_pending(token_)||!client_->awaiting(now)))){close_stream(now);return {};}
    // Both roles may have just called a live authority provider. Do
    // not start a new receive using an expired platform observation.
    if(!refresh_tick(now))return {};
    const auto capacity=client_?input_.size():challenged_request_size+1;
    auto n=recv(stream_.fd_,input_.data()+used_,capacity-used_,MSG_DONTWAIT);
    const auto error=errno;
    // Neither role may report pending or act on a receive result after
    // the boundary consumes the original local budget. Preserve errno.
    if(!refresh_tick(now))return {};
    if(n<0){
        if(error==EAGAIN||error==EWOULDBLOCK||error==EINTR)return {ChallengeTcpProgress::pending,{}};
        if(!finish_close(now))return {};
        return {ChallengeTcpProgress::io_failed,{}};
    }
    if(n>0){
        used_+=static_cast<std::size_t>(n);
        if(used_>=capacity){close_stream(now);return {};}
        return {ChallengeTcpProgress::pending,{}};
    }
    auto data=std::span(input_).first(used_);
    if(client_){
        auto claim=client_->finish(data,true,now);
        // A slow live credential callback or signature verification
        // can consume the budget. Never expose a late verified claim.
        if(!refresh_tick(now))return {};
        if(!finish_close(now))return {};
        return {claim?ChallengeTcpProgress::verified:ChallengeTcpProgress::refused,claim};
    }
    auto reply=server_->handle_wire(token_,data,true,now);
    if(!reply){close_stream(now);return {};}
    // A valid response may have been constructed using the original tick
    // by a slow provider. Do not initiate a new stale send. This is not a
    // hard bound on send/close, nor a rollback of an already applied STOP.
    if(!refresh_tick(now))return {};
    const bool sent=send_once(stream_.fd_,std::span(reply->bytes).first(reply->size));
    // Suppress late local completion, not previously emitted bytes or
    // an already applied mock STOP. This is not a bound on close latency.
    if(!refresh_tick(now))return {};
    if(!finish_close(now))return {};
    return {sent?ChallengeTcpProgress::sent:ChallengeTcpProgress::io_failed,{}};
}
void ChallengeTcp::cancel(std::optional<NetworkTick> now) noexcept {
    if(busy_)return;
    Busy busy(busy_);
    if(!clock(now))return;
    close_stream(now);
}
bool LocalClientExchange::begin_issued(std::uint16_t port,IssuedLocalRequest const& issued,
    NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(busy_||phase_!=Phase::idle)return false;
    const auto* owner=tcp_.client_->provision_owner();
    if(!owner||!owner->matches_issued(issued)){phase_=Phase::terminal;return false;}
    // The raw begin snapshots by value before its live credential callback.
    // The fixed client credential is checked again there and at signing.
    return begin(port,issued.request_,deadline,now);
}
bool LocalClientExchange::begin(std::uint16_t port,ApiRequest request,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||phase_!=Phase::idle)return false;
    Busy busy(busy_);
    // Capture the entire request and deadline before the live credential
    // callback. A refusal opens no socket and consumes no new operation.
    request_=request;deadline_=deadline;
    const auto refresh=[&]() noexcept {
        if(tcp_.clock_mode_!=ChallengeClock::platform)return true;
        const auto fresh=platform_monotonic_tick();
        if(!now||!platform_within_deadline(fresh,*now,deadline_))return false;
        now=fresh;return true;
    };
    // Authority observation can consume the original budget. Do not
    // initiate a stale connection, or retain a connector when its SDK
    // start boundary itself crosses the cutoff. No operation is reserved.
    if(!port||!tcp_.client_->preflight(request_,deadline_,now)||!refresh()||
       !connector_.begin(port,deadline_,now)||!refresh()){
        connector_.cancel();phase_=Phase::terminal;return false;
    }
    phase_=Phase::connecting;return true;
}
ChallengeTcpResult LocalClientExchange::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(phase_==Phase::connecting){
        switch(tcp_.start_connected_client(connector_,request_,deadline_,now)){
        case ConnectedClientStart::pending:return {ChallengeTcpProgress::pending,{}};
        case ConnectedClientStart::started:
            phase_=Phase::exchanging;
            return {ChallengeTcpProgress::pending,{}};
        case ConnectedClientStart::refused:
            connector_.cancel();phase_=Phase::terminal;return {};
        }
    }
    if(phase_!=Phase::exchanging)return {};
    auto result=tcp_.step(now);
    if(result.progress!=ChallengeTcpProgress::pending)phase_=Phase::terminal;
    return result;
}
bool LocalClientExchange::completion_current(std::optional<NetworkTick> now) const noexcept {
    if(tcp_.clock_mode_!=ChallengeClock::platform)return true;
    // A final server authority read occurs after the client owner has
    // returned. Preserve this endpoint's own original client cutoff too.
    const auto fresh=platform_monotonic_tick();
    return now&&tcp_.last_&&platform_within_deadline(fresh,*now,deadline_)&&
        *fresh>=*tcp_.last_;
}
void LocalClientExchange::cancel(std::optional<NetworkTick> now) noexcept {
    if(busy_||phase_==Phase::terminal)return;
    Busy busy(busy_);
    connector_.cancel();
    if(phase_==Phase::exchanging)tcp_.cancel(now);
    phase_=Phase::terminal;
}
}
