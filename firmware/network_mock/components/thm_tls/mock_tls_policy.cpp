#include "thm/mock_tls_policy.hpp"
#include <limits>
namespace thm {
MockTlsPolicy::MockTlsPolicy(TrustPolicy p) noexcept : policy_(p) {
    if(!p.revision||!p.challenge_lifetime)fault_=true;
    for(auto const& rule:p.rules)if(!rule.peer||!rule.anchor)fault_=true;
}
std::optional<std::size_t> MockTlsPolicy::index(TrustTransport t) noexcept {
    switch(t){
    case TrustTransport::http:return 0;
    case TrustTransport::mqtt:return 1;
    case TrustTransport::websocket:return 2;
    }
    return std::nullopt;
}
void MockTlsPolicy::clear_pending() noexcept {
    for(auto& lane:lanes_)lane.clear();
}
bool MockTlsPolicy::refresh(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(fault_)return false;
    if(now_&&t<*now_){fault_=true;link_.reset();clear_pending();return false;}
    now_=t;
    if(!link||!*link||*link<highest_link_||(*link==highest_link_&&!link_)){
        link_.reset();clear_pending();return false;
    }
    if(*link>highest_link_){highest_link_=*link;link_=link;clear_pending();}
    for(auto& lane:lanes_)if(lane.pending_nonce&&t>=lane.deadline)lane.clear();
    return true;
}
std::optional<TrustChallenge> MockTlsPolicy::begin(TrustScope s,std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!refresh(link,t))return std::nullopt;
    auto const i=index(s.transport);
    if(!i||s.link!=*link_||!s.session)return std::nullopt;
    auto& lane=lanes_[*i];
    if(s.session<=lane.highest_session)return std::nullopt;
    if(nonce_==std::numeric_limits<std::uint64_t>::max()||
       policy_.challenge_lifetime>std::numeric_limits<Tick>::max()-t){
        fault_=true;clear_pending();return std::nullopt;
    }
    // A newer session explicitly supersedes the lane's prior pending proof.
    lane.highest_session=s.session;
    lane.pending_nonce=++nonce_;lane.deadline=t+policy_.challenge_lifetime;
    return TrustChallenge{s,lane.pending_nonce,policy_.revision,lane.deadline};
}
TrustDecision MockTlsPolicy::evaluate(TrustEvidence const& e,std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!refresh(link,t))return {TrustStatus::unavailable};
    auto const i=index(e.challenge.scope.transport);
    if(!i)return {TrustStatus::denied};
    auto& lane=lanes_[*i];
    auto const scope=TrustScope{e.challenge.scope.transport,*link_,lane.highest_session};
    if(!lane.pending_nonce||e.challenge!=TrustChallenge{scope,lane.pending_nonce,policy_.revision,lane.deadline})
        return {TrustStatus::stale};
    lane.clear(); // consume matching challenge on either outcome
    auto const& rule=policy_.rules[*i];
    if(e.peer!=rule.peer||e.anchor!=rule.anchor||!e.chain_verified||
       !e.name_verified||!e.validity_verified||!e.secure_transport)
        return {TrustStatus::denied};
    return {TrustStatus::verified_fixture,scope,e.peer};
}
void MockTlsPolicy::cancel(TrustScope s,std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!refresh(link,t))return;
    auto const i=index(s.transport);
    if(!i)return;
    auto& lane=lanes_[*i];
    if(lane.pending_nonce&&s.link==*link_&&s.session==lane.highest_session)lane.clear();
}
void MockTlsPolicy::revoke_all() noexcept {
    // Permanent fixture policy retirement: construct a new owner only after
    // the composition has retired all previous sessions and observations.
    fault_=true;link_.reset();clear_pending();
}
}
