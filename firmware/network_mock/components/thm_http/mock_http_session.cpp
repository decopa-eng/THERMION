#include "thm/mock_http_session.hpp"
#include <limits>
namespace thm {
MockHttpSession::MockHttpSession(HttpSessionPolicy p) noexcept : policy_(p) {
    if(!p.expected_peer||!p.lifetime||!p.maximum_sessions) retire(true);
}
void MockHttpSession::retire(bool terminal) noexcept {
    terminal_=terminal_||terminal;
    deadline_.reset();
    last_event_.reset();
    phase_=owned_?HttpPhase::retiring:(terminal_?HttpPhase::faulted:HttpPhase::idle);
}
bool MockHttpSession::time(Tick t) noexcept {
    if(terminal_) return false;
    if(last_now_&&t<*last_now_) {
        current_link_.reset(); retire(true); return false;
    }
    last_now_=t; return true;
}
bool MockHttpSession::refresh(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!time(t)) return false;
    if(!link||!*link||*link<highest_link_||
       (*link==highest_link_&&!current_link_)) {
        current_link_.reset();
        if(owned_) retire();
        return false;
    }
    if(*link>highest_link_) {
        highest_link_=*link; current_link_=link;
        if(owned_) retire();
    }
    if(deadline_&&t>=*deadline_) retire();
    return true;
}
HttpResult MockHttpSession::begin(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!refresh(link,t)) return HttpResult::unavailable;
    if(owned_) return HttpResult::rejected;
    if(sessions_>=policy_.maximum_sessions) {retire(true);return HttpResult::unavailable;}
    if(policy_.lifetime>std::numeric_limits<Tick>::max()-t) {
        retire(true);return HttpResult::unavailable;
    }
    ++sessions_;
    owned_=HttpSessionIdentity{*current_link_,sessions_};
    deadline_=t+policy_.lifetime;
    last_event_.reset();
    phase_=HttpPhase::connecting;
    return HttpResult::accepted;
}
HttpResult MockHttpSession::event(HttpEvent e,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto const was_active=owned_.has_value()&&phase_!=HttpPhase::retiring;
    auto const current=refresh(link,t);
    if(phase_==HttpPhase::retiring&&was_active) return HttpResult::retired;
    if(!current) return HttpResult::unavailable;
    if(!owned_||phase_==HttpPhase::retiring||e.identity!=*owned_) return HttpResult::ignored;
    auto const sequence=last_event_?last_event_->sequence:0;
    if(e.sequence && e.sequence<sequence) return HttpResult::ignored;
    if(last_event_&&e.sequence==sequence) {
        if(e==*last_event_) return HttpResult::ignored;
        retire();return HttpResult::retired;
    }
    if(!e.sequence||e.sequence-sequence!=1) {retire();return HttpResult::retired;}
    auto const plain=e.verdict==PeerVerdict::absent&&e.peer==0;
    switch(e.kind) {
    case HttpEventKind::connected:
        if(phase_==HttpPhase::connecting&&plain) {
            last_event_=e;phase_=HttpPhase::connected;return HttpResult::accepted;
        }
        break;
    case HttpEventKind::trust_result:
        if(phase_==HttpPhase::connected&&e.verdict==PeerVerdict::verified&&
           e.peer==policy_.expected_peer) {
            last_event_=e;phase_=HttpPhase::peer_verified;return HttpResult::accepted;
        }
        break;
    case HttpEventKind::application_ready:
        if(phase_==HttpPhase::peer_verified&&plain) {
            last_event_=e;phase_=HttpPhase::application_ready;return HttpResult::accepted;
        }
        break;
    case HttpEventKind::failed: break;
    }
    retire();return HttpResult::retired;
}
HttpSessionView MockHttpSession::observe(std::optional<std::uint64_t> link,Tick t) noexcept {
    (void)refresh(link,t);
    auto const app=phase_==HttpPhase::application_ready;
    auto const verified=app||phase_==HttpPhase::peer_verified;
    return {phase_,owned_,deadline_,owned_.has_value(),
            verified||phase_==HttpPhase::connected,verified,app};
}
void MockHttpSession::cancel() noexcept {retire();}
HttpResult MockHttpSession::cleanup_complete(HttpSessionIdentity id,std::optional<std::uint64_t> link,Tick t) noexcept {
    // Require retirement on method entry, not retirement caused by this ack.
    auto const matching=owned_&&phase_==HttpPhase::retiring&&*owned_==id;
    (void)refresh(link,t);
    if(!matching) return HttpResult::ignored;
    owned_.reset();
    retire();
    return HttpResult::accepted;
}
}
