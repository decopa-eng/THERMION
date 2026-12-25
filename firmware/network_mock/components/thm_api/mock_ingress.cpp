#include "thm/mock_ingress.hpp"
namespace thm {
IngressResult validate_mock_ingress(std::span<std::uint8_t const> body,TrustScope scope,
    std::uint32_t principal,std::uint64_t sequence,std::optional<AuthObservation> observation,
    AuthPort port,Tick now) noexcept {
    // Scope transport and observation are trusted composition metadata, not body fields.
    // Refresh the owner before rejecting malformed or unavailable ingress.
    auto const live=port.context&&port.observe&&
        port.observe(port.context,scope.transport,observation,now);
    if(body.size()!=3||body[0]!=api_mock_revision||!principal||!sequence||
       !scope.link||!scope.session)return {IngressStatus::malformed};
    auto const op=static_cast<FixtureOperation>(body[1]);
    if((op!=FixtureOperation::read_status&&op!=FixtureOperation::display_preference)||
       (op==FixtureOperation::read_status&&body[2]!=0)||
       (op==FixtureOperation::display_preference&&body[2]>100))return {IngressStatus::malformed};
    if(!live||!port.authorize||!observation||!observation->application_ready||
       observation->scope!=scope||now>=observation->deadline)return {IngressStatus::unavailable};
    // Snapshot the value before the synchronous callback. The provider may
    // share the caller's mutable input storage; never reread it afterwards.
    auto const value=body[2];
    auto const decision=port.authorize(port.context,
        AuthRequest{scope,principal,sequence,op,value},observation,now);
    // Correlate every field against the original scalars, without keeping
    // a complete second request alive across the returned decision.
    if(decision.status!=AuthStatus::allowed_fixture||!decision.request)return {IngressStatus::denied};
    auto const& r=*decision.request;
    if(r.scope!=scope||r.principal!=principal||r.sequence!=sequence||
       r.operation!=op||r.value!=value)return {IngressStatus::denied};
    return {IngressStatus::validated_fixture,decision.request};
}
}
