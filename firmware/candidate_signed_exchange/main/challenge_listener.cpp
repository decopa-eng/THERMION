#include "challenge_listener.hpp"
#include "platform_clock.hpp"
#include <cerrno>
#include <fcntl.h>
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
CredentialPort ChallengeListener::scoped_credentials() const noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& self=*static_cast<ChallengeListener const*>(p);
        auto live=self.credentials_.current();
        return !self.retired_&&self.bound_&&live==self.bound_?live:std::nullopt;
    }};
}
ChallengeListener::ChallengeListener(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl,AuthKey seed,ChallengeClock clock) noexcept:
    network_(n),credentials_(c),bound_(c.current()),server_(n,scoped_credentials(),s,m,ttl,seed),transport_(server_,clock){
    // The listener's own copy survives its first credential callback.
    // The signer independently erases its copy; erase ours on every path.
    sodium_memzero(seed.data(),seed.size());
}
ChallengeListener::ChallengeListener(NetworkStatusPort n,PeerProvisionOwner& owner,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl,AuthKey seed,ChallengeClock clock) noexcept:
    ChallengeListener(n,owner.checked_port(),s,m,ttl,seed,clock){
    provision_=&owner;
    sodium_memzero(seed.data(),seed.size());
    const auto pin=server_.public_key();
    if(!pin||!bound_||!owner.matches_pair(*bound_,*pin))retire();
    else server_.provision_=&owner;
}
ChallengeListener::~ChallengeListener(){retire();}
void ChallengeListener::retire() noexcept {
    retired_=true;active_=false;port_=0;reserved_.reset();reserved_deadline_=0;
    // Retire the private signer before canceling the transport. A missing
    // or stale last_ during local cleanup must not cause the transport's
    // clock-failure path to tick the shared provisioning authority.
    server_.retire();
    listener_.reset();transport_.cancel(last_);bound_.reset();
}
bool ChallengeListener::live(std::optional<NetworkTick> now) noexcept {
    if(retired_)return false;
    const bool clock_ok=now&&(!last_||*now>=*last_);
    const bool network_ok=clock_ok&&bound_&&*now<expiry_&&*now<bound_->expiry&&
        addressed_identity(network_.current(now),now)==bound_->network;
    auto current=provision_?provision_->checked_at(now):credentials_.current();
    if(!network_ok||!bound_||current!=bound_||!server_.public_key()){
        retire();return false;
    }
    last_=now;return true;
}
bool ChallengeListener::open(NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(busy_||opened_||retired_)return false;
    Busy busy(busy_);opened_=true;expiry_=expiry;
    if(!bound_||!bound_->generation||!bound_->network.link||!bound_->network.address||!bound_->session||
       bound_->lane!=TransportLane::http||!nonzero_auth_bytes(bound_->key)||!nonzero_auth_bytes(bound_->epoch)||
       (!bound_->status&&!bound_->stop)||expiry>bound_->expiry||!live(now)){retire();return false;}
    if(!admission_current(now,expiry_))return false;
    listener_.fd_=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(!listener_.valid()){retire();return false;}
    if(!admission_current(now,expiry_))return false;
    auto fd=listener_.fd_;
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    if(lwip_fcntl(fd,F_SETFL,O_NONBLOCK)<0){retire();return false;}
#else
    auto flags=fcntl(fd,F_GETFL,0);
    if(flags<0){retire();return false;}
    if(!admission_current(now,expiry_))return false;
    if(fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0){retire();return false;}
#endif
    if(!admission_current(now,expiry_))return false;
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    socklen_t len=sizeof(addr);
    if(bind(fd,reinterpret_cast<sockaddr*>(&addr),len)!=0){retire();return false;}
    if(!admission_current(now,expiry_))return false;
    if(listen(fd,1)!=0){retire();return false;}
    if(!admission_current(now,expiry_))return false;
    if(getsockname(fd,reinterpret_cast<sockaddr*>(&addr),&len)!=0||len!=sizeof(addr)||
       addr.sin_family!=AF_INET||ntohl(addr.sin_addr.s_addr)!=INADDR_LOOPBACK||!addr.sin_port){retire();return false;}
    if(!admission_current(now,expiry_))return false;
    if(!live(now)){retire();return false;}
    // A valid final borrowed receipt cannot publish an already expired port.
    if(!admission_current(now,expiry_))return false;
    port_=ntohs(addr.sin_port);return true;
}
bool ChallengeListener::eligible(SessionToken t,NetworkTick deadline,NetworkTick now) const noexcept {
    return bound_&&!active_&&t.lane==TransportLane::http&&t.network==bound_->network&&
        t.session==bound_->session&&t.operation&&t.operation>watermark_&&
        deadline>now&&deadline<=expiry_&&
        (!provision_||provision_->operation_available(*bound_,t.operation,false));
}
bool ChallengeListener::admission_current(std::optional<NetworkTick>& now,NetworkTick deadline) noexcept {
    if(transport_.clock_mode_!=ChallengeClock::platform)return true;
    const auto fresh=platform_monotonic_tick();
    // A live authority callback may return its original valid receipt
    // after the operation cutoff. Recheck before reserving or accepting;
    // do not retime the receipt or inject a bad tick into shared owners.
    if(!now||!fresh||*fresh<*now||*fresh>=expiry_){
        retire();return false;
    }
    now=fresh;
    return *fresh<deadline;
}
ChallengeAccept ChallengeListener::accept_once(SessionToken t,NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(busy_||reserved_)return ChallengeAccept::rejected;
    Busy busy(busy_);
    return accept_snapshot(t,deadline,now);
}
ChallengeAccept ChallengeListener::accept_snapshot(SessionToken t,NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    if(!opened_||!live(now))return ChallengeAccept::retired;
    if(!eligible(t,deadline,*now))return ChallengeAccept::rejected;
    if(!admission_current(now,deadline))return retired_?ChallengeAccept::retired:ChallengeAccept::rejected;
    auto fd=accept(listener_.fd_,nullptr,nullptr);
    const auto error=errno;
    if(fd<0){
        // A nonblocking empty accept can still return after the operation
        // budget. Do not publish a stale pending disposition.
        if(error==EAGAIN||error==EWOULDBLOCK||error==EINTR){
            if(!admission_current(now,deadline))return retired_?ChallengeAccept::retired:ChallengeAccept::rejected;
            return ChallengeAccept::pending;
        }
        retire();return ChallengeAccept::retired;
    }
    OwnedStream incoming(fd);
    // An accepted connection burns the reservation even if its frame is bad,
    // times out or transport cannot take ownership. Polls without accept do not.
    watermark_=t.operation;
    if(provision_){
        // No provider callback since the eligibility check and accept.
        // Burn the shared operation before another peer can accept it.
        if(!provision_->consume_operation(*bound_,t.operation,false)){retire();return ChallengeAccept::retired;}
        server_.accepted_operation_=t.operation;
    }
    // The accepted descriptor and operation are already owned. A late
    // accept must burn that operation, but must not invoke another live
    // authority callback or admit a transport with its expired budget.
    if(!admission_current(now,deadline)){
        server_.accepted_operation_=0;server_.reserved_intent_={};
        return retired_?ChallengeAccept::retired:ChallengeAccept::rejected;
    }
    if(!live(now))return ChallengeAccept::retired;
    if(!transport_.begin_server(static_cast<OwnedStream&&>(incoming),t,deadline,now)){
        server_.accepted_operation_=0;server_.reserved_intent_={};
        if(!server_.public_key()){retire();return ChallengeAccept::retired;}
        return ChallengeAccept::rejected;
    }
    active_=true;return ChallengeAccept::accepted;
}
ChallengeTcpResult ChallengeListener::step(std::optional<NetworkTick> now) noexcept {
    if(busy_||reserved_)return {};
    Busy busy(busy_);
    return step_active(now);
}
ChallengeTcpResult ChallengeListener::step_active(std::optional<NetworkTick> now) noexcept {
    if(!opened_||!live(now)||!active_)return {};
    auto result=transport_.step(now);
    if(result.progress!=ChallengeTcpProgress::pending){
        active_=false;server_.accepted_operation_=0;server_.reserved_intent_={};
    }
    if(!server_.public_key())retire();
    return result;
}
bool ChallengeListener::reserve_issued(IssuedLocalRequest const& issued,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_||reserved_||active_||!provision_||!provision_->matches_issued(issued)||
       deadline>issued.request_.expiry)return false;
    // Copy ALL intent fields before the live credential callback; the
    // caller may replace its IssuedLocalRequest object in that callback.
    const auto request=issued.request_;
    if(!reserve_snapshot(request.token,deadline,now,true))return false;
    server_.reserved_intent_={request.mode_generation,request.expiry,request.operation};
    return true;
}
bool ChallengeListener::reserve(SessionToken token,NetworkTick deadline,std::optional<NetworkTick> now) noexcept {
    return reserve_snapshot(token,deadline,now,false);
}
bool ChallengeListener::reserve_snapshot(SessionToken token,NetworkTick deadline,
    std::optional<NetworkTick> now,bool issued) noexcept {
    if(busy_||reserved_||active_)return false;
    Busy busy(busy_);
    if(!opened_||!live(now)||!eligible(token,deadline,*now))return false;
    if(!admission_current(now,deadline)){
        // The trusted service has already consumed an issued operation.
        // Preserve its terminal endpoint cleanup even when refusal now
        // occurs before installing the reservation or opening a client.
        if(issued&&!retired_)retire();
        return false;
    }
    server_.reserved_intent_={};
    reserved_=token;reserved_deadline_=deadline;return true;
}
ChallengeTcpResult ChallengeListener::poll_reserved(std::optional<NetworkTick> now) noexcept {
    if(busy_||!reserved_)return {};
    Busy busy(busy_);
    if(!active_){
        // Values passed by copy before callbacks. A refused pending
        // reservation retires the listener to drain its untrusted queue.
        const auto accepted=accept_snapshot(*reserved_,reserved_deadline_,now);
        if(accepted==ChallengeAccept::pending||accepted==ChallengeAccept::accepted)
            return {ChallengeTcpProgress::pending,{}};
        retire();return {};
    }
    auto result=step_active(now);
    if(result.progress!=ChallengeTcpProgress::pending){
        reserved_.reset();reserved_deadline_=0;
    }
    return result;
}
bool ChallengeListener::sent_current(std::uint64_t operation,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    if(!opened_||!now||*now>=deadline||active_||reserved_||watermark_!=operation||
       !live(now)||!bound_||!provision_)return false;
    if(!admission_current(now,deadline))return false;
    // The last live provider callback may have driven a different peer.
    // Check both shared watermarks AFTER it, without another callback.
    return provision_->accepted_operation_current(*bound_,operation)&&
           provision_->signed_operation_current(*bound_,operation);
}
void ChallengeListener::stop() noexcept {
    if(busy_)return;
    Busy busy(busy_);retire();
}
LocalIssuedExchange::~LocalIssuedExchange(){
    // The client's own transport destructor closes its exact reservation
    // using the last observed client tick. Never invent a tick here.
    if(phase_==Phase::active||phase_==Phase::awaiting_reply)listener_.stop();
}
void LocalIssuedExchange::fail(std::optional<NetworkTick> client_now) noexcept {
    phase_=Phase::terminal;
    client_.cancel(client_now);
    listener_.stop();
}
bool LocalIssuedExchange::begin(IssuedLocalRequest const& issued,NetworkTick server_deadline,
    std::optional<NetworkTick> server_now,NetworkTick client_deadline,
    std::optional<NetworkTick> client_now) noexcept {
    if(busy_||phase_!=Phase::idle)return false;
    Busy busy(busy_);
    // Both endpoints must use the same immutable issuance snapshot even
    // when a provider callback replaces the caller's original object.
    const auto request=issued;
    if(!client_now||client_deadline<=*client_now||
       !listener_.reserve_issued(request,server_deadline,server_now)){
        phase_=Phase::terminal;return false;
    }
    operation_=request.token().operation;
    server_deadline_=server_deadline;
    phase_=Phase::active;
    if(!client_.begin_issued(listener_.port(),request,client_deadline,client_now)){
        fail(client_now);return false;
    }
    return true;
}
ChallengeTcpResult LocalIssuedExchange::step(std::optional<NetworkTick> server_now,
    std::optional<NetworkTick> client_now) noexcept {
    if(busy_||(phase_!=Phase::active&&phase_!=Phase::awaiting_reply))return {};
    Busy busy(busy_);
    auto result=client_.step(client_now);
    if(phase_==Phase::awaiting_reply){
        if((result.progress!=ChallengeTcpProgress::pending&&
            (result.progress!=ChallengeTcpProgress::verified||!result.claim))||
           !listener_.sent_current(operation_,server_deadline_,server_now)||
           !client_.completion_current(client_now)){
            fail(client_now);return {};
        }
        if(result.progress==ChallengeTcpProgress::verified){
            phase_=Phase::terminal;return result;
        }
        return {ChallengeTcpProgress::pending,{}};
    }
    if(result.progress!=ChallengeTcpProgress::pending){fail(client_now);return {};}
    if(phase_==Phase::active){
        const auto server=listener_.poll_reserved(server_now);
        if(server.progress==ChallengeTcpProgress::sent)phase_=Phase::awaiting_reply;
        else if(server.progress!=ChallengeTcpProgress::pending){fail(client_now);return {};}
    }
    return {ChallengeTcpProgress::pending,{}};
}
void LocalIssuedExchange::cancel(std::optional<NetworkTick> client_now) noexcept {
    if(busy_||phase_==Phase::terminal)return;
    Busy busy(busy_);
    if(phase_==Phase::idle){phase_=Phase::terminal;return;}
    fail(client_now);
}
bool LocalIssuedService::begin(ApiOperation operation,std::uint64_t mode_generation,
    NetworkTick server_deadline,std::optional<NetworkTick> server_now,
    NetworkTick client_deadline,std::optional<NetworkTick> client_now,bool local_approval) noexcept {
    if(busy_||exchange_||!local_approval||!server_now||!client_now||
       server_deadline<=*server_now||client_deadline<=*client_now)return false;
    Busy busy(busy_);
    auto* issuer=listener_.provision_;
    if(!issuer||client_.provision_owner()!=issuer||!listener_.port()||
       listener_.busy_||listener_.active_||listener_.reserved_||
       client_.busy_||client_.pending_||!client_.ready_||client_.retired_)return false;
    // Issuance is itself live checked. The operation is consumed even if
    // a later endpoint refuses. Use one server-domain expiry/deadline.
    auto issued=issuer->issue_bound_request(operation,mode_generation,server_deadline,server_now,local_approval);
    if(!issued)return false;
    exchange_.emplace(client_,listener_,clock_mode_);
    if(!exchange_->begin(*issued,server_deadline,server_now,client_deadline,client_now)){
        exchange_.reset();return false;
    }
    return true;
}
ChallengeTcpResult LocalIssuedService::step(std::optional<NetworkTick> server_now,
    std::optional<NetworkTick> client_now) noexcept {
    if(busy_||!exchange_)return {};
    Busy busy(busy_);
    auto result=exchange_->step(server_now,client_now);
    if(result.progress!=ChallengeTcpProgress::pending)exchange_.reset();
    return result;
}
void LocalIssuedService::cancel(std::optional<NetworkTick> client_now) noexcept {
    if(busy_||!exchange_)return;
    Busy busy(busy_);
    exchange_->cancel(client_now);
    exchange_.reset();
}
LocalIssuedRuntime::LocalIssuedRuntime(PeerProvisionOwner& issuer,NetworkStatusPort network,
    ApiStatusPort status,thm::MockModes& modes,NetworkTick ttl,AuthKey client_seed,
    AuthKey server_seed,EntropyAuthorityPort authority,ChallengeClock clock) noexcept:
    entropy_(authority),client_(issuer,client_seed,entropy_.port()),
    listener_(network,issuer,status,modes,ttl,server_seed,clock),service_(client_,listener_,clock){
    // Both input snapshots existed before any provider callback.
    sodium_memzero(client_seed.data(),client_seed.size());
    sodium_memzero(server_seed.data(),server_seed.size());
}
void LocalIssuedRuntime::shutdown() noexcept {
    retired_=true;
    // Destructor-based exact-token cancellation uses the last client
    // observation, never the server clock or an invented tick.
    service_.exchange_.reset();
    listener_.stop();
    client_.retire();
}
bool LocalIssuedRuntime::idle_current(std::optional<NetworkTick> server_now,
    std::optional<NetworkTick> client_now) noexcept {
    // No active exchange: awaiting() observes the client without making
    // a reservation, and listener.step() observes but cannot dispatch.
    if(client_.awaiting(client_now)||!client_.ready_||client_.retired_)return false;
    (void)listener_.step(server_now);
    return listener_.port()!=0;
}
bool LocalIssuedRuntime::open(NetworkTick expiry,std::optional<NetworkTick> server_now,
    std::optional<NetworkTick> client_now) noexcept {
    if(busy_||started_||retired_)return false;
    Busy busy(busy_);started_=true;
    if(!entropy_.observe_lease()||client_.awaiting(client_now)||!client_.ready_||
       client_.retired_||!listener_.open(expiry,server_now)){
        shutdown();return false;
    }
    return true;
}
bool LocalIssuedRuntime::begin(ApiOperation operation,std::uint64_t mode_generation,
    NetworkTick server_deadline,std::optional<NetworkTick> server_now,
    NetworkTick client_deadline,std::optional<NetworkTick> client_now,bool local_approval) noexcept {
    if(busy_||!running()||active()||!local_approval||!server_now||!client_now||
       server_deadline<=*server_now||client_deadline<=*client_now)return false;
    Busy busy(busy_);
    // Observe the bound lease before issuing or reserving a new operation.
    // The actual RNG fill independently rechecks it around the read.
    if(!entropy_.observe_lease()){shutdown();return false;}
    if(service_.begin(operation,mode_generation,server_deadline,server_now,client_deadline,client_now,local_approval))return true;
    if(!listener_.port()||!client_.ready_||client_.retired_)shutdown();
    return false;
}
ChallengeTcpResult LocalIssuedRuntime::step(std::optional<NetworkTick> server_now,
    std::optional<NetworkTick> client_now) noexcept {
    if(busy_||!running()||!active())return {};
    Busy busy(busy_);
    auto result=service_.step(server_now,client_now);
    if(result.progress!=ChallengeTcpProgress::pending&&result.progress!=ChallengeTcpProgress::verified)shutdown();
    return result;
}
bool LocalIssuedRuntime::poll_idle(std::optional<NetworkTick> server_now,
    std::optional<NetworkTick> client_now) noexcept {
    if(busy_||!running()||active())return false;
    Busy busy(busy_);
    if(!entropy_.observe_lease()||!idle_current(server_now,client_now)){shutdown();return false;}
    return true;
}
void LocalIssuedRuntime::stop() noexcept {
    if(busy_||retired_)return;
    Busy busy(busy_);shutdown();
}
bool PlatformIssuedRuntime::observe(std::optional<NetworkTick> now,std::optional<NetworkTick> deadline) noexcept {
    if(!deadline||!platform_within_deadline(now,last_,*deadline)){runtime_.stop();return false;}
    last_=*now;return true;
}
bool PlatformIssuedRuntime::open_until(NetworkTick expiry) noexcept {
    if(runtime_.busy_||runtime_.started_||runtime_.retired_)return false;
    const auto now=platform_monotonic_tick();
    return observe(now,expiry)&&runtime_.open(expiry,now,now)&&
        observe(platform_monotonic_tick(),expiry);
}
bool PlatformIssuedRuntime::begin_for(ApiOperation operation,std::uint64_t mode_generation,
    NetworkTick duration,bool local_approval) noexcept {
    if(runtime_.busy_||!runtime_.running()||runtime_.active()||!local_approval)return false;
    const auto lifetime=runtime_.server_cleanup_deadline();
    const auto now=platform_monotonic_tick();
    if(!observe(now,lifetime))return false;
    const auto deadline=platform_deadline(now,duration);
    if(!deadline)return false;
    const bool begun=runtime_.begin(operation,mode_generation,*deadline,now,*deadline,now,local_approval);
    if(!runtime_.running())return false;
    // On a clean pre-admission refusal only the listener lifetime applies.
    // On acceptance preserve the original (not a renewed) operation budget.
    return observe(platform_monotonic_tick(),begun?deadline:lifetime)&&begun;
}
ChallengeTcpResult PlatformIssuedRuntime::step() noexcept {
    if(runtime_.busy_||!runtime_.running()||!runtime_.active())return {};
    const auto deadline=runtime_.server_cleanup_deadline();
    const auto now=platform_monotonic_tick();
    if(!observe(now,deadline))return {};
    const auto result=runtime_.step(now,now);
    // A verified reply consumes the exchange slot. Use the deadline captured
    // BEFORE stepping, not the longer idle listener lifetime. A callback can
    // return its valid original receipt after the operation has expired.
    // Refusal retires both endpoints and suppresses the claim; it does not
    // undo an already delivered logical STOP or revoke the shared grant.
    if(runtime_.running()&&!observe(platform_monotonic_tick(),deadline))return {};
    return result;
}
bool PlatformIssuedRuntime::poll_idle() noexcept {
    if(runtime_.busy_||!runtime_.running()||runtime_.active())return false;
    const auto lifetime=runtime_.server_cleanup_deadline();
    const auto now=platform_monotonic_tick();
    return observe(now,lifetime)&&runtime_.poll_idle(now,now)&&
        observe(platform_monotonic_tick(),lifetime);
}
}
