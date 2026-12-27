#include "thm/signed_http_socket_owner.hpp"
namespace thm::candidate {
namespace {
struct Busy {bool& value;explicit Busy(bool& v) noexcept:value(v){value=true;}~Busy(){value=false;}};
}
SessionReadPort SignedHttpSocketOwner::input() noexcept {
    return {this,[](void* p,SessionToken t,std::optional<NetworkTick> now) noexcept -> std::optional<SessionPayload>{
        auto& s=*static_cast<SignedHttpSocketOwner*>(p);
        if(!s.busy_||!s.receiver_||s.active_!=t)return {};
        return s.receiver_->take_unverified(now);
    }};
}
SignedHttpSocketOwner::SignedHttpSocketOwner(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,thm::MockModes& m,NetworkTick ttl) noexcept:
    network_(n),signed_(TransportLane::http,input(),n,c,s,m,ttl){}
bool SignedHttpSocketOwner::clock(std::optional<NetworkTick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){
        terminal_=true;receiver_.reset();active_.reset();return false;
    }
    last_now_=now;return true;
}
bool SignedHttpSocketOwner::begin(int fd,SessionToken t,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(busy_)return false;
    Busy b(busy_);
    if(!clock(now)||active_||fd<0||t.lane!=TransportLane::http||!t.network.link||!t.network.address||
       !t.session||!t.operation||expiry<=*now)return false;
    if(watermark_&&(t.session<watermark_->session||(t.session==watermark_->session&&
       (t.network!=watermark_->network||t.operation<=watermark_->operation))))return false;
    if(addressed_identity(network_.current(now),now)!=t.network)return false;
    // Reserve before receiving, including invalid/aborted operations.
    watermark_=active_=t;
    receiver_.emplace(network_,fd,t,expiry);return true;
}
SignedSocketResult SignedHttpSocketOwner::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy b(busy_);
    if(!clock(now)||!receiver_||!active_)return {};
    auto progress=receiver_->step(now);
    if(progress==ApiSocketProgress::pending)return {SignedSocketProgress::pending,{}};
    ApiReply reply{};
    if(progress==ApiSocketProgress::unverified_frame)reply=signed_.handle(*active_,now);
    receiver_.reset();active_.reset();
    return {SignedSocketProgress::finished,reply};
}
bool SignedHttpSocketOwner::cancel() noexcept {
    if(busy_||!active_)return false;
    receiver_.reset();active_.reset();return true;
}
}
