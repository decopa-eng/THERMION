#include "thm/mock_auth.hpp"
#include <algorithm>
namespace thm {
MockAuth::MockAuth(AuthPolicy p) noexcept : policy_(p) {
    if(!p.lifetime||!p.rules[0].principal||!p.rules[1].principal||
       p.rules[0].principal==p.rules[1].principal)fault_=true;
    for(auto const& r:p.rules)
        if(r.role!=FixtureRole::viewer&&r.role!=FixtureRole::editor)fault_=true;
}
std::optional<std::size_t> MockAuth::index(TrustTransport t) noexcept {
    switch(t){
    case TrustTransport::http:return 0;
    case TrustTransport::mqtt:return 1;
    case TrustTransport::websocket:return 2;
    }
    return std::nullopt;
}
void MockAuth::clear(Lane& lane) noexcept {
    lane.principal=0;lane.deadline=0;lane.observed_deadline=0;
}
bool MockAuth::time(Tick t) noexcept {
    if(fault_)return false;
    if(now_&&t<*now_){revoke_all();return false;}
    now_=t;
    for(auto& l:lanes_)if(l.principal&&t>=l.deadline)clear(l);
    return true;
}
bool MockAuth::live(Lane& lane,TrustTransport transport,std::optional<AuthObservation> obs,Tick t) noexcept {
    if(!lane.principal)return false;
    auto const scope=TrustScope{transport,lane.highest_link,lane.highest_session};
    if(!obs||!obs->application_ready||obs->scope!=scope||
       obs->deadline!=lane.observed_deadline||t>=obs->deadline){
        clear(lane);return false;
    }
    return true;
}
std::optional<AuthBinding> MockAuth::bind(AuthObservation obs,std::uint32_t principal,bool verified,Tick t) noexcept {
    if(!time(t))return std::nullopt;
    auto const i=index(obs.scope.transport);
    if(!i||!obs.scope.link||!obs.scope.session)return std::nullopt;
    auto& lane=lanes_[*i];
    if(obs.scope.session<=lane.highest_session||obs.scope.link<lane.highest_link)return std::nullopt;
    // New generation retires older binding, even if identity verification fails.
    clear(lane);lane.highest_session=obs.scope.session;lane.highest_link=obs.scope.link;lane.sequence=0;
    auto const rule=std::find_if(policy_.rules.begin(),policy_.rules.end(),[principal](auto const& r){return r.principal==principal;});
    if(!verified||!obs.application_ready||t>=obs.deadline||rule==policy_.rules.end())return std::nullopt;
    auto const deadline=t+std::min(policy_.lifetime,obs.deadline-t);
    lane.observed_deadline=obs.deadline;lane.deadline=deadline;lane.principal=principal;
    return AuthBinding{obs.scope,principal,deadline};
}
AuthDecision MockAuth::authorize(AuthRequest const& r,std::optional<AuthObservation> obs,Tick t) noexcept {
    if(!time(t))return {AuthStatus::unavailable};
    auto const i=index(r.scope.transport);
    if(!i)return {AuthStatus::denied};
    auto& lane=lanes_[*i];
    if(!live(lane,r.scope.transport,obs,t))return {AuthStatus::unavailable};
    if(r.scope.link!=lane.highest_link||r.scope.session!=lane.highest_session||
       r.principal!=lane.principal)return {AuthStatus::denied};
    if(!r.sequence||r.sequence<=lane.sequence)return {AuthStatus::stale};
    // Consume correlated attempt even on denial; it cannot be replayed later.
    lane.sequence=r.sequence;
    auto const rule=std::find_if(policy_.rules.begin(),policy_.rules.end(),[&r](auto const& x){return x.principal==r.principal;});
    if(rule==policy_.rules.end())return {AuthStatus::denied};
    if(r.operation==FixtureOperation::read_status&&r.value==0)return {AuthStatus::allowed_fixture,r};
    if(r.operation==FixtureOperation::display_preference&&r.value<=100&&rule->role==FixtureRole::editor)
        return {AuthStatus::allowed_fixture,r};
    return {AuthStatus::denied};
}
void MockAuth::revoke(TrustScope scope,Tick t) noexcept {
    if(!time(t))return;
    auto const i=index(scope.transport);
    if(!i)return;
    auto& lane=lanes_[*i];
    if(lane.principal&&scope.link==lane.highest_link&&scope.session==lane.highest_session)clear(lane);
}
void MockAuth::revoke_all() noexcept {
    fault_=true;for(auto& l:lanes_)clear(l);
}
bool MockAuth::observe(TrustTransport transport,std::optional<AuthObservation> obs,Tick t) noexcept {
    if(!time(t))return false;
    auto const i=index(transport);
    return i&&live(lanes_[*i],transport,obs,t);
}
AuthPort MockAuth::port() noexcept {
    return {this,[](void* p,TrustTransport transport,std::optional<AuthObservation> o,Tick t) noexcept{
        return static_cast<MockAuth*>(p)->observe(transport,o,t);
    },[](void* p,AuthRequest const& r,std::optional<AuthObservation> o,Tick t) noexcept{
        return static_cast<MockAuth*>(p)->authorize(r,o,t);
    }};
}
}
