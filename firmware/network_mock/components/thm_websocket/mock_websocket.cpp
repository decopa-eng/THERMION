#include "thm/mock_websocket.hpp"
#include <algorithm>
#include <limits>
namespace thm {
MockWebSocket::MockWebSocket(WsPolicy p) noexcept : policy_(p) {
    if(!p.session_lifetime||!p.message_lifetime||!p.maximum_sessions||
       !p.maximum_frames||!p.expected_peer)retire(true);
}
void MockWebSocket::clear_body() noexcept {
    body_.fill(0);received_=0;first_frame_=0;partial_=false;complete_=false;message_deadline_.reset();
}
void MockWebSocket::retire(bool terminal) noexcept {
    terminal_=terminal_||terminal;
    clear_body();session_deadline_.reset();
    phase_=owned_?WsPhase::retiring:(terminal_?WsPhase::faulted:WsPhase::idle);
}
bool MockWebSocket::refresh(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(terminal_)return false;
    if(now_&&t<*now_){link_live_=false;retire(true);return false;}
    now_=t;
    if(!link||!*link||*link<highest_link_||(*link==highest_link_&&!link_live_)){
        link_live_=false;if(owned_)retire();return false;
    }
    if(*link>highest_link_){
        highest_link_=*link;link_live_=true;if(owned_)retire();
    }
    if((session_deadline_&&t>=*session_deadline_)||(message_deadline_&&t>=*message_deadline_))retire();
    return true;
}
WsResult MockWebSocket::correlate(WsSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto const active=owned_&&phase_!=WsPhase::retiring;
    auto const valid=refresh(link,t);
    if(active&&phase_==WsPhase::retiring)return WsResult::retired;
    if(!valid)return WsResult::unavailable;
    if(!owned_||phase_==WsPhase::retiring||id!=*owned_)return WsResult::ignored;
    return WsResult::accepted;
}
WsResult MockWebSocket::begin(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!refresh(link,t))return WsResult::unavailable;
    if(owned_)return WsResult::rejected;
    if(sessions_>=policy_.maximum_sessions||policy_.session_lifetime>std::numeric_limits<Tick>::max()-t){
        retire(true);return WsResult::unavailable;
    }
    ++sessions_;owned_=WsSessionId{highest_link_,sessions_};frames_=0;
    session_deadline_=t+policy_.session_lifetime;phase_=WsPhase::connecting;
    return WsResult::accepted;
}
WsResult MockWebSocket::step(WsSessionId id,WsStep s,std::uint32_t peer,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto const r=correlate(id,link,t);if(r!=WsResult::accepted)return r;
    if(s==WsStep::connected&&phase_==WsPhase::connecting&&!peer)phase_=WsPhase::connected;
    else if(s==WsStep::peer_verified&&phase_==WsPhase::connected&&peer==policy_.expected_peer)phase_=WsPhase::peer_verified;
    else if(s==WsStep::ready&&phase_==WsPhase::peer_verified&&!peer)phase_=WsPhase::ready;
    else {retire();return WsResult::retired;}
    return WsResult::accepted;
}
WsResult MockWebSocket::frame(WsSessionId id,std::uint64_t sequence,WsKind kind,bool final,std::span<std::uint8_t const> bytes,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto const r=correlate(id,link,t);if(r!=WsResult::accepted)return r;
    if(phase_!=WsPhase::ready)return WsResult::rejected;
    // Decoded frame sequence is a fixture correlation identity, not a wire field.
    // Ordered input is mandatory; duplicates cannot silently hide contradictions.
    if(!sequence||sequence<=frames_||sequence-frames_!=1||sequence>policy_.maximum_frames){
        retire();return WsResult::retired;
    }
    frames_=static_cast<std::uint32_t>(sequence);
    if(kind==WsKind::ping||kind==WsKind::pong||kind==WsKind::close){
        if(!final||bytes.size()>ws_mock_control_capacity||kind==WsKind::close){
            retire();return WsResult::retired;
        }
        return WsResult::control_observed;
    }
    // Binary only; text and unsupported kinds are unavailable in this witness.
    if(complete_||((kind==WsKind::binary)&&partial_)||
       ((kind==WsKind::continuation)&&!partial_)||
       (kind!=WsKind::binary&&kind!=WsKind::continuation)){
        retire();return WsResult::retired;
    }
    if(kind==WsKind::binary){
        // A new binary message requires neither partial nor complete data.
        // Construction, take and retirement already clear inactive storage.
        received_=0;first_frame_=frames_;
        // Clamp before addition: no overflow even near max tick.
        message_deadline_=t+std::min(policy_.message_lifetime,*session_deadline_-t);
        partial_=true;
    }
    if(received_>body_.size()||bytes.size()>body_.size()-received_){
        retire();return WsResult::retired;
    }
    // Empty decoded fragments carry framing semantics only.
    if(!bytes.empty())std::copy(bytes.begin(),bytes.end(),body_.data()+received_);
    received_=static_cast<std::uint8_t>(received_+bytes.size());
    if(final){partial_=false;complete_=true;}
    return WsResult::accepted;
}
std::optional<WsMessage> MockWebSocket::take(WsSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    // Construct directly in the return object; a historical copy must outlive clearing.
    std::optional<WsMessage> result;
    if(correlate(id,link,t)==WsResult::accepted&&complete_){
        result.emplace(WsMessageId{id,first_frame_},body_,static_cast<std::size_t>(received_));
        clear_body();
    }
    return result;
}
WsView MockWebSocket::observe(std::optional<std::uint64_t> link,Tick t) noexcept {
    (void)refresh(link,t);
    return {phase_,owned_,session_deadline_,message_deadline_,owned_.has_value(),partial_,complete_,received_,frames_};
}
void MockWebSocket::cancel() noexcept {retire();}
WsResult MockWebSocket::cleanup_complete(WsSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto const matching=owned_&&phase_==WsPhase::retiring&&id==*owned_;
    (void)refresh(link,t);if(!matching)return WsResult::ignored;
    owned_.reset();retire();return WsResult::accepted;
}
}
