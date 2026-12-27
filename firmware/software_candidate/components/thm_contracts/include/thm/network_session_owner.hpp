#pragma once
#include "thm/network_session.hpp"
namespace thm::candidate {
// Single serialized session and operation per provider. No sockets or wire
// parsing. Borrowed network owner must outlive this owner and its readers.
template<TransportLane Lane>
class NetworkSessionOwner final {
    static_assert(Lane==TransportLane::http||Lane==TransportLane::mqtt||Lane==TransportLane::websocket);
    enum class Phase : std::uint8_t { idle,receiving,complete,consumed };
    NetworkStatusPort network_;
    std::optional<NetworkTick> last_now_{};
    std::optional<NetworkIdentity> identity_{};
    std::uint64_t session_{},last_session_{},last_operation_{};
    NetworkTick session_expiry_{},operation_expiry_{};
    bool retired_{true},terminal_{};
    std::optional<SessionToken> active_{};
    Phase phase_{Phase::idle};
    std::size_t expected_{},received_{};
    std::array<std::uint8_t,session_capacity> bytes_{};
    void clear_operation() noexcept {
        active_.reset();phase_=Phase::idle;expected_=received_=0;operation_expiry_=0;bytes_.fill(0);
    }
    void clear_session() noexcept {clear_operation();session_=0;session_expiry_=0;}
    [[nodiscard]] bool sync(std::optional<NetworkTick> now) noexcept {
        if(terminal_)return false;
        auto live=addressed_identity(network_.current(now),now);
        if(!now||(last_now_&&*now<*last_now_)){terminal_=true;clear_session();return false;}
        last_now_=now;
        if(!live){retired_=true;clear_session();return false;}
        if(identity_&&*live!=*identity_&&
           (live->link<identity_->link||(live->link==identity_->link&&live->address<=identity_->address))){
            retired_=true;clear_session();return false;
        }
        if(!identity_||*live!=*identity_){clear_session();identity_=live;retired_=false;}
        if(retired_)return false;
        if(session_&&*now>=session_expiry_)clear_session();
        if(active_&&*now>=operation_expiry_)clear_operation();
        return true;
    }
    [[nodiscard]] bool owns(SessionToken t) const noexcept{return active_==t;}
public:
    explicit NetworkSessionOwner(NetworkStatusPort p) noexcept:network_(p){}
    NetworkSessionOwner(NetworkSessionOwner const&)=delete;
    NetworkSessionOwner& operator=(NetworkSessionOwner const&)=delete;
    [[nodiscard]] SessionResult begin(NetworkIdentity id,std::uint64_t session,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||identity_!=id||session_||!session||session<=last_session_||expiry<=*now)return SessionResult::refused;
        last_session_=session_=session;last_operation_=0;session_expiry_=expiry;return SessionResult::accepted;
    }
    [[nodiscard]] SessionResult start(SessionToken t,std::size_t size,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!session_||active_||t.lane!=Lane||t.network!=identity_||t.session!=session_||
           !t.operation||t.operation<=last_operation_||!size||size>bytes_.size()||expiry<=*now||expiry>session_expiry_)return SessionResult::refused;
        last_operation_=t.operation;active_=t;expected_=size;operation_expiry_=expiry;phase_=Phase::receiving;return SessionResult::accepted;
    }
    [[nodiscard]] SessionResult fragment(SessionToken t,std::size_t offset,std::span<std::uint8_t const> data,bool final,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!owns(t)||phase_!=Phase::receiving)return SessionResult::refused;
        if(offset!=received_||data.empty()||data.size()>expected_-received_||final!=(data.size()==expected_-received_)){
            clear_operation();return SessionResult::retired;
        }
        for(auto b:data)bytes_[received_++]=b;
        if(final){phase_=Phase::complete;return SessionResult::complete;}
        return SessionResult::accepted;
    }
    [[nodiscard]] std::optional<SessionPayload> take(SessionToken t,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!owns(t)||phase_!=Phase::complete)return {};
        SessionPayload p{t,received_,bytes_};bytes_.fill(0);phase_=Phase::consumed;return p;
    }
    [[nodiscard]] SessionResult notify(SessionToken t,bool ok,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!owns(t)||phase_!=Phase::consumed)return SessionResult::refused;
        clear_operation();return ok?SessionResult::notified:SessionResult::notification_failed;
    }
    [[nodiscard]] SessionResult cancel(SessionToken t,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!owns(t))return SessionResult::refused;
        clear_operation();return SessionResult::retired;
    }
    [[nodiscard]] SessionResult end(NetworkIdentity id,std::uint64_t session,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||identity_!=id||!session_||session_!=session)return SessionResult::refused;
        clear_session();return SessionResult::retired;
    }
    [[nodiscard]] SessionReadPort port() & noexcept {
        return {this,[](void* p,SessionToken t,std::optional<NetworkTick> now) noexcept{return static_cast<NetworkSessionOwner*>(p)->take(t,now);}};
    }
    SessionReadPort port() &&=delete;
};
using HttpSessionOwner=NetworkSessionOwner<TransportLane::http>;
using MqttSessionOwner=NetworkSessionOwner<TransportLane::mqtt>;
using WebSocketSessionOwner=NetworkSessionOwner<TransportLane::websocket>;
}
