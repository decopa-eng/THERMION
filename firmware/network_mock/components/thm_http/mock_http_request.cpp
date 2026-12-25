#include "thm/mock_http_request.hpp"
#include <algorithm>
#include <limits>
namespace thm {
MockHttpRequest::MockHttpRequest(RequestPolicy p) noexcept : policy_(p) {
    if(!p.lifetime||!p.maximum_requests||p.response_limit>mock_response_capacity) retire(true);
}
void MockHttpRequest::retire(bool terminal) noexcept {
    terminal_=terminal_||terminal;
    deadline_.reset(); declared_.reset(); verdict_.reset(); received_=0;
    buffer_.fill(0);
    phase_=owned_?RequestPhase::retiring:(terminal_?RequestPhase::faulted:RequestPhase::idle);
}
bool MockHttpRequest::refresh(HttpSessionView const& s,Tick t) noexcept {
    if(terminal_) return false;
    if(now_&&t<*now_) {session_deadline_.reset();retire(true);return false;}
    now_=t;
    auto const ready=s.phase==HttpPhase::application_ready&&s.cleanup_required&&
        s.transport_connected&&s.peer_verified&&s.application_ready&&s.identity&&
        s.identity->link&&s.identity->session&&s.deadline&&t<*s.deadline;
    if(!ready) {
        session_deadline_.reset();
        if(owned_) retire();
        return false;
    }
    auto const id=*s.identity;
    if(id.session<highest_session_||id.link<highest_link_||
       (id.session==highest_session_&&(!session_deadline_||id.link!=highest_link_||
          s.deadline!=session_deadline_))) {
        session_deadline_.reset();
        if(owned_) retire();
        return false;
    }
    if(id.session>highest_session_) {
        highest_session_=id.session;highest_link_=id.link;
        session_deadline_=s.deadline;
        if(owned_) retire();
    }
    if(deadline_&&t>=*deadline_) retire();
    return true;
}
RequestResult MockHttpRequest::correlate(RequestIdentity id,HttpSessionView const& s,Tick t) noexcept {
    auto const active=owned_.has_value()&&phase_!=RequestPhase::retiring;
    auto const valid=refresh(s,t);
    if(active&&phase_==RequestPhase::retiring) return RequestResult::retired;
    if(!valid) return RequestResult::unavailable;
    if(!owned_||phase_==RequestPhase::retiring||id!=*owned_) return RequestResult::ignored;
    return RequestResult::accepted;
}
RequestResult MockHttpRequest::begin(HttpSessionView const& s,Tick t) noexcept {
    if(!refresh(s,t)) return RequestResult::unavailable;
    if(owned_) return RequestResult::rejected;
    if(requests_>=policy_.maximum_requests||policy_.lifetime>std::numeric_limits<Tick>::max()-t) {
        retire(true);return RequestResult::unavailable;
    }
    ++requests_;owned_=RequestIdentity{HttpSessionIdentity{highest_link_,highest_session_},requests_};
    deadline_=std::min(t+policy_.lifetime,*session_deadline_);
    phase_=RequestPhase::waiting_response;
    return RequestResult::accepted;
}
RequestResult MockHttpRequest::response(RequestIdentity id,std::size_t size,HttpSessionView const& s,Tick t) noexcept {
    auto const r=correlate(id,s,t);if(r!=RequestResult::accepted) return r;
    if(phase_!=RequestPhase::waiting_response||size>policy_.response_limit) {retire();return RequestResult::retired;}
    declared_=static_cast<std::uint8_t>(size);phase_=RequestPhase::collecting;return RequestResult::accepted;
}
RequestResult MockHttpRequest::append(RequestIdentity id,std::size_t offset,std::span<std::uint8_t const> bytes,HttpSessionView const& s,Tick t) noexcept {
    auto const r=correlate(id,s,t);if(r!=RequestResult::accepted) return r;
    if(phase_!=RequestPhase::collecting||!declared_||offset!=received_||
       bytes.empty()||received_>*declared_||bytes.size()>static_cast<std::size_t>(*declared_-received_)) {
        retire();return RequestResult::retired;
    }
    // All bounds checked before the copy, including offset and remaining size.
    std::copy(bytes.begin(),bytes.end(),buffer_.data()+received_);
    received_=static_cast<std::uint8_t>(received_+bytes.size());return RequestResult::accepted;
}
RequestResult MockHttpRequest::complete(RequestIdentity id,HttpSessionView const& s,Tick t) noexcept {
    auto const r=correlate(id,s,t);if(r!=RequestResult::accepted) return r;
    if(phase_!=RequestPhase::collecting||!declared_||received_!=*declared_) {
        retire();return RequestResult::retired;
    }
    phase_=RequestPhase::transport_complete;return RequestResult::accepted;
}
RequestResult MockHttpRequest::decide(RequestIdentity id,ApplicationVerdict v,HttpSessionView const& s,Tick t) noexcept {
    auto const r=correlate(id,s,t);if(r!=RequestResult::accepted) return r;
    if(phase_!=RequestPhase::transport_complete||
       (v!=ApplicationVerdict::accepted&&v!=ApplicationVerdict::rejected)) {
        retire();return RequestResult::retired;
    }
    // The body is no longer available after an application decision.
    // Clear internal storage immediately; retain only counts and outcome.
    buffer_.fill(0);
    verdict_=v;phase_=RequestPhase::application_decided;return RequestResult::accepted;
}
std::optional<ResponseCopy> MockHttpRequest::copy_response(RequestIdentity id,HttpSessionView const& s,Tick t) noexcept {
    if(correlate(id,s,t)!=RequestResult::accepted||phase_!=RequestPhase::transport_complete) return std::nullopt;
    return std::optional<ResponseCopy>{std::in_place,id,buffer_,static_cast<std::size_t>(received_)};
}
RequestView MockHttpRequest::observe(HttpSessionView const& s,Tick t) noexcept {
    (void)refresh(s,t);
    return {phase_,owned_,deadline_,received_,declared_,owned_.has_value(),
            phase_==RequestPhase::transport_complete||phase_==RequestPhase::application_decided,verdict_};
}
void MockHttpRequest::cancel() noexcept {retire();}
RequestResult MockHttpRequest::cleanup_complete(RequestIdentity id,HttpSessionView const& s,Tick t) noexcept {
    auto const matching=owned_&&phase_==RequestPhase::retiring&&*owned_==id;
    (void)refresh(s,t);
    if(!matching) return RequestResult::ignored;
    owned_.reset();retire();return RequestResult::accepted;
}
}
