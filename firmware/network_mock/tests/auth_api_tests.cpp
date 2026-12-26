#include "thm/mock_auth.hpp"
#include "thm/mock_ingress.hpp"
#include <array>
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* s){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr AuthPolicy policy{{AuthRule{11,FixtureRole::viewer},AuthRule{22,FixtureRole::editor}},5};
constexpr TrustScope http{TrustTransport::http,1,1},mqtt{TrustTransport::mqtt,1,1},http2{TrustTransport::http,2,2};
constexpr AuthObservation h{http,20,true},m{mqtt,20,true},h2{http2,20,true};
constexpr std::array<std::uint8_t,3> read{1,1,0},edit{1,2,50};
constexpr auto valid=IngressStatus::validated_fixture,denied=IngressStatus::denied,malformed=IngressStatus::malformed;
AuthRequest req(TrustScope s,std::uint32_t principal,std::uint64_t seq,FixtureOperation op=FixtureOperation::read_status,std::uint8_t value=0){return {s,principal,seq,op,value};}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockAuth>);
    MockAuth a(policy);
    check(!a.bind(h,11,false,0),"unverified identity denied");
    check(!a.bind(h,11,true,0),"failed generation cannot renew");
    check(a.bind(h2,11,true,0).has_value(),"new viewer generation");
    check(a.bind(m,22,true,0).has_value(),"independent editor");
    auto port=a.port();
    auto call=[&](auto const& body,TrustScope s,std::uint32_t p,std::uint64_t n,std::optional<AuthObservation> o,Tick t){
        return validate_mock_ingress(body,s,p,n,o,port,t);
    };
    auto r=call(read,http2,11,1,h2,0);
    check(r.status==valid&&r.candidate==req(http2,11,1),"viewer read");
    check(call(read,http2,11,1,h2,0).status==denied,"replay");
    check(call(edit,http2,11,2,h2,0).status==denied,"viewer mutation denied");
    check(call(read,http2,11,2,h2,0).status==denied,"denied sequence consumed");
    check(call(edit,mqtt,22,1,m,0).status==valid,"editor fixture candidate");
    check(call(edit,mqtt,11,2,m,0).status==denied,"wrong principal");
    check(call(read,mqtt,22,2,m,0).status==valid,"wrong principal not consuming");
    check(call(read,http2,11,3,AuthObservation{http,20,true},0).status==IngressStatus::unavailable,"cross scope rejected");
    // Mismatched observation retires the HTTP binding. Start a fresh independent fixture for later tests.
    constexpr TrustScope http3{TrustTransport::http,3,3};
    constexpr AuthObservation h3{http3,20,true};
    check(a.bind(h3,11,true,0).has_value(),"new binding after mismatch");
    check(call(read,mqtt,22,3,m,0).status==valid,"other lane unaffected");
    check(call(read,http3,11,0,h3,0).status==malformed,"zero sequence");
    for(auto bad:{std::array<std::uint8_t,3>{2,1,0},{1,0,0},{1,1,1},{1,2,101},{1,255,0}}){
        check(call(bad,http3,11,4,h3,0).status==malformed,"invalid body");
    }
    std::array<std::uint8_t,4> extra{1,1,0,0};
    check(call(extra,http3,11,4,h3,0).status==malformed,"extra bytes");
    check(validate_mock_ingress({},http3,11,4,h3,port,0).status==malformed,"empty input");
    check(call(read,http3,11,4,h3,0).status==valid,"malformed input not admitted");
    check(validate_mock_ingress(read,http3,11,5,h3,{},0).status==IngressStatus::unavailable,"missing service");
    int dummy=0;
    AuthPort mismatch{&dummy,[](void*,TrustTransport,std::optional<AuthObservation>,Tick) noexcept{return true;},[](void*,AuthRequest const& r,std::optional<AuthObservation>,Tick) noexcept{
        auto other=r;++other.sequence;return AuthDecision{AuthStatus::allowed_fixture,other};
    }};
    check(validate_mock_ingress(read,http3,11,5,h3,mismatch,0).status==denied,"wrong returned correlation");
    check(call(read,http3,11,5,h3,5).status==IngressStatus::unavailable,"inclusive auth expiry");
    check(!a.bind(h3,11,true,5),"expired generation cannot renew");
    MockAuth changed(policy);check(changed.bind(h,22,true,0).has_value(),"deadline setup");
    auto altered=h;altered.deadline=21;
    check(changed.authorize(req(http,22,1),altered,1).status==AuthStatus::unavailable,"deadline cannot extend");
    check(changed.authorize(req(http,22,2),h,1).status==AuthStatus::unavailable,"no resurrection");
    MockAuth rotate(policy);check(rotate.bind(h,22,true,0).has_value(),"rotation setup");
    check(!rotate.bind(h2,22,false,1),"new denied generation retires old");
    check(rotate.authorize(req(http,22,1),h,1).status==AuthStatus::unavailable,"old binding retired");
    check(!rotate.bind(h2,22,true,1),"failed new generation not renewable");
    MockAuth lost(policy);check(lost.bind(h,22,true,0).has_value(),"loss setup");
    check(lost.authorize(req(http,22,1),std::nullopt,1).status==AuthStatus::unavailable,"loss clears binding");
    check(lost.authorize(req(http,22,2),h,1).status==AuthStatus::unavailable,"old observation cannot revive");
    check(lost.bind(h2,22,true,1).has_value(),"new binding");
    lost.revoke(http,1);
    check(lost.authorize(req(http2,22,1),h2,1).status==AuthStatus::allowed_fixture,"old revoke no effect");
    lost.revoke(http2,1);
    check(lost.authorize(req(http2,22,2),h2,1).status==AuthStatus::unavailable,"scope revoked");
    MockAuth clock(policy);check(clock.bind(h,22,true,2).has_value(),"clock setup");
    check(clock.authorize(req(http,22,1),h,1).status==AuthStatus::unavailable&&!clock.bind(h2,22,true,3),"clock fault latched");
    MockAuth max(policy);constexpr auto end=std::numeric_limits<Tick>::max();
    auto near=h;near.deadline=end;
    auto binding=max.bind(near,22,true,end-2);
    check(binding&&binding->deadline==end,"deadline clamps before addition");
    check(max.authorize(req(http,22,1),near,end).status==AuthStatus::unavailable,"max deadline expires");
    MockAuth revoke(policy);check(revoke.bind(h,22,true,0).has_value()&&revoke.bind(m,22,true,0).has_value(),"all lanes");
    revoke.revoke_all();
    check(revoke.authorize(req(http,22,1),h,0).status==AuthStatus::unavailable&&
          revoke.authorize(req(mqtt,22,1),m,0).status==AuthStatus::unavailable,"all lanes retired");
    for(unsigned i=0;i<4;++i){
        auto bad=policy;
        if(i==0){bad.lifetime=0;}
        if(i==1){bad.rules[0].principal=0;}
        if(i==2){bad.rules[1].principal=11;}
        if(i==3){bad.rules[0].role=static_cast<FixtureRole>(255);}
        MockAuth x(bad);check(!x.bind(h,22,true,0),"invalid policy");
    }
    // API must forward live observation loss even when malformed bytes would
    // otherwise short-circuit authorization.
    MockAuth ingress_loss(policy);
    check(ingress_loss.bind(h,22,true,0).has_value()&&ingress_loss.bind(m,22,true,0).has_value(),"ingress loss setup");
    auto lp=ingress_loss.port();
    check(validate_mock_ingress({},http,22,1,std::nullopt,lp,1).status==malformed,"malformed loss input");
    check(validate_mock_ingress(read,http,22,1,h,lp,1).status==IngressStatus::unavailable,"old observation cannot revive after malformed loss");
    check(validate_mock_ingress(read,mqtt,22,1,m,lp,1).status==valid,"other transport remains active");
    check(ingress_loss.bind(h2,22,true,1).has_value(),"new session after ingress loss");
    check(validate_mock_ingress(read,http2,22,1,std::nullopt,lp,2).status==IngressStatus::unavailable,"valid body loss");
    check(validate_mock_ingress(edit,http2,22,1,h2,lp,2).status==IngressStatus::unavailable,"lost generation not reauthorized");
    MockAuth stale_request(policy);check(stale_request.bind(h2,22,true,0).has_value(),"stale request setup");
    check(validate_mock_ingress(read,http,22,1,h2,stale_request.port(),0).status==IngressStatus::unavailable,"old request with current observation");
    check(validate_mock_ingress(read,http2,22,1,h2,stale_request.port(),0).status==valid,"old request cannot revoke current observed scope");
    // Full-width identifiers are retained even though redundant bindings
    // are no longer stored in each lane.
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    constexpr TrustScope wide_scope{TrustTransport::http,wide,wide};
    constexpr AuthObservation wide_obs{wide_scope,20,true};
    constexpr TrustScope ws_scope{TrustTransport::websocket,1,1};
    constexpr AuthObservation ws_obs{ws_scope,20,true};
    MockAuth compact(policy);
    auto bound=compact.bind(wide_obs,22,true,0);
    check(bound&&bound->scope==wide_scope&&bound->principal==22&&bound->deadline==5,"reconstructed full binding");
    check(compact.bind(m,11,true,0).has_value()&&compact.bind(ws_obs,22,true,0).has_value(),"three lanes independent");
    compact.revoke(http,0);
    check(compact.authorize(req(wide_scope,22,wide),wide_obs,0).status==AuthStatus::allowed_fixture,"old narrow revoke cannot alias");
    check(compact.authorize(req(wide_scope,22,1),wide_obs,0).status==AuthStatus::stale,"full replay sequence");
    check(compact.authorize(req(http,22,wide+1),wide_obs,0).status==AuthStatus::denied,"full scope comparison");
    check(compact.authorize(req(wide_scope,22,wide+1),wide_obs,0).status==AuthStatus::allowed_fixture,"wrong scope not consumed");
    compact.revoke(wide_scope,0);
    check(compact.authorize(req(wide_scope,22,wide+2),wide_obs,0).status==AuthStatus::unavailable,"cleared principal cannot authorize");
    check(compact.authorize(req(mqtt,11,1),m,0).status==AuthStatus::allowed_fixture&&
          compact.authorize(req(ws_scope,22,1),ws_obs,0).status==AuthStatus::allowed_fixture,"other lanes survive");
    check(!compact.bind(wide_obs,22,true,0),"revoked full generation cannot revive");
    // A denied provider response, even one containing an exact request,
    // must never expose candidate storage to the caller.
    int context=0;
    AuthPort denied_port{&context,[](void*,TrustTransport,std::optional<AuthObservation>,Tick) noexcept{return true;},
        [](void*,AuthRequest const& q,std::optional<AuthObservation>,Tick) noexcept{return AuthDecision{AuthStatus::denied,q};}};
    auto withheld=validate_mock_ingress(read,http,22,1,h,denied_port,0);
    check(withheld.status==IngressStatus::denied&&!withheld.candidate,"negative provider candidate removed");
    AuthPort absent_port{&context,[](void*,TrustTransport,std::optional<AuthObservation>,Tick) noexcept{return true;},
        [](void*,AuthRequest const&,std::optional<AuthObservation>,Tick) noexcept{return AuthDecision{AuthStatus::allowed_fixture};}};
    withheld=validate_mock_ingress(read,http,22,1,h,absent_port,0);
    check(withheld.status==IngressStatus::denied&&!withheld.candidate,"missing provider candidate removed");
    MockAuth incomplete(policy);
    check(incomplete.bind(h,22,true,0).has_value()&&incomplete.bind(m,22,true,0).has_value(),"partial port setup");
    auto partial=incomplete.port();partial.authorize=nullptr;
    check(validate_mock_ingress({},http,22,1,std::nullopt,partial,1).status==malformed,"partial port still forwards malformed loss");
    check(validate_mock_ingress(read,http,22,1,h,incomplete.port(),1).status==IngressStatus::unavailable,"loss cannot revive after partial port");
    check(validate_mock_ingress(read,mqtt,22,1,m,partial,1).status==IngressStatus::unavailable,"missing authorizer denies valid input");
    check(validate_mock_ingress(read,mqtt,22,1,m,incomplete.port(),1).status==valid,"other lane and sequence intact");
    check(incomplete.bind(h2,22,true,1).has_value(),"new binding");
    check(validate_mock_ingress(read,http2,22,1,std::nullopt,partial,2).status==IngressStatus::unavailable,"partial port forwards valid body loss");
    check(validate_mock_ingress(read,http2,22,1,h2,incomplete.port(),2).status==IngressStatus::unavailable,"lost generation cannot revive");
    // Independent correlation matrix, including full-width scope/sequence
    // values, every returned field, unknown verdict and missing request.
    struct Probe {
        AuthStatus status{};
        unsigned variant{};
        unsigned observations{},authorizations{};
        bool ordered{true};
        std::array<std::uint8_t,3> body{1,2,50};
        bool mutate{};
        static bool observe(void* p,TrustTransport transport,
                            std::optional<AuthObservation> o,Tick tick) noexcept {
            auto& x=*static_cast<Probe*>(p);
            ++x.observations;
            x.ordered=x.ordered&&x.observations==1&&x.authorizations==0&&
                o&&o->scope.transport==transport&&tick==1;
            return true;
        }
        static AuthDecision authorize(void* p,AuthRequest const& q,
                                     std::optional<AuthObservation> o,Tick tick) noexcept {
            auto& x=*static_cast<Probe*>(p);
            ++x.authorizations;
            x.ordered=x.ordered&&x.observations==1&&x.authorizations==1&&o&&
                o->scope==q.scope&&q.principal==22&&q.operation==FixtureOperation::display_preference&&
                q.value==50&&tick==1;
            if(x.mutate)x.body[2]=99;
            auto other=q;
            switch(x.variant){
            case 0:return {x.status};
            case 1:break;
            case 2:other.scope.transport=TrustTransport::mqtt;break;
            case 3:other.scope.link=1;break;
            case 4:other.scope.session=1;break;
            case 5:other.principal=11;break;
            case 6:other.sequence=1;break;
            case 7:other.operation=FixtureOperation::read_status;break;
            case 8:other.value=99;break;
            default:break;
            }
            return {x.status,other};
        }
        AuthPort port() noexcept {return {this,observe,authorize};}
    };
    for(auto status:{AuthStatus::allowed_fixture,AuthStatus::denied,AuthStatus::stale,
                     AuthStatus::unavailable,static_cast<AuthStatus>(255)}){
        for(unsigned variant=0;variant<9;++variant){
            for(bool mutate:{false,true}){
                Probe x;x.status=status;x.variant=variant;x.mutate=mutate;
                auto const result=validate_mock_ingress(x.body,wide_scope,22,wide,wide_obs,x.port(),1);
                bool const allowed=status==AuthStatus::allowed_fixture&&variant==1;
                check(result.status==(allowed?valid:denied),"matrix correlation verdict");
                check(allowed?result.candidate==req(wide_scope,22,wide,FixtureOperation::display_preference,50):
                    !result.candidate,"matrix exact candidate or absent");
                check(x.ordered&&x.observations==1&&x.authorizations==1,"matrix callback order/count");
                check(x.body[2]==(mutate?99:50),"matrix callback mutation fixture");
            }
        }
    }
    // The observation callback must run even for malformed input, but
    // the authorizer must not receive it.
    Probe malformed_probe;
    malformed_probe.body[0]=2;
    auto const invalid=validate_mock_ingress(malformed_probe.body,wide_scope,22,wide,wide_obs,malformed_probe.port(),1);
    check(invalid.status==malformed&&!invalid.candidate,"matrix malformed withheld");
    check(malformed_probe.ordered&&malformed_probe.observations==1&&
          malformed_probe.authorizations==0,"matrix malformed observation only");
    // Exact boundary values on the result slot; the synchronous port may
    // echo the request, but denied results must never publish the slot.
    for(auto body:{read,std::array<std::uint8_t,3>{1,2,0},{1,2,100}}){
        for(bool allow:{false,true}){
            AuthPort echo{&allow,[](void*,TrustTransport,std::optional<AuthObservation>,Tick) noexcept{return true;},
                [](void* context,AuthRequest const& q,std::optional<AuthObservation>,Tick) noexcept{
                    return AuthDecision{*static_cast<bool*>(context)?AuthStatus::allowed_fixture:AuthStatus::denied,q};
                }};
            auto const principal=std::numeric_limits<std::uint32_t>::max();
            auto const sequence=std::numeric_limits<std::uint64_t>::max();
            auto const expected=req(wide_scope,principal,sequence,static_cast<FixtureOperation>(body[1]),body[2]);
            auto const result=validate_mock_ingress(body,wide_scope,principal,sequence,wide_obs,echo,1);
            check(result.status==(allow?valid:denied),"result slot boundary verdict");
            check(allow?result.candidate==expected:!result.candidate,"result slot exact boundary or absent");
        }
    }
    // Fixed two-rule lookup must remain independent of policy slot order,
    // role, transport lane, full-width principal and denied replay.
    for(bool reversed:{false,true}){
        constexpr auto high=std::numeric_limits<std::uint32_t>::max();
        AuthPolicy ordered{{AuthRule{1,FixtureRole::viewer},AuthRule{high,FixtureRole::editor}},5};
        if(reversed){
            auto const first=ordered.rules[0];
            ordered.rules[0]=ordered.rules[1];
            ordered.rules[1]=first;
        }
        for(auto transport:{TrustTransport::http,TrustTransport::mqtt,TrustTransport::websocket}){
            TrustScope const scope{transport,1,1};
            AuthObservation const obs{scope,20,true};
            for(auto principal:{std::uint32_t{1},high,std::uint32_t{2},std::uint32_t{0}}){
                MockAuth owner(ordered);
                auto const binding=owner.bind(obs,principal,true,0);
                bool const admitted=principal==1||principal==high;
                check(binding.has_value()==admitted,"rule lookup identity");
                if(binding)check(binding->principal==principal&&binding->scope==scope&&binding->deadline==5,
                    "rule lookup exact binding");
                auto const read_result=owner.authorize(req(scope,principal,1),obs,0);
                check(read_result.status==(admitted?AuthStatus::allowed_fixture:AuthStatus::unavailable),
                    "rule lookup read verdict");
                check(admitted?read_result.request==req(scope,principal,1):!read_result.request,
                    "rule lookup read correlation");
                for(auto value:{std::uint8_t{0},std::uint8_t{100},std::uint8_t{101}}){
                    auto const sequence=std::uint64_t{2}+value;
                    auto const request=req(scope,principal,sequence,FixtureOperation::display_preference,value);
                    auto const result=owner.authorize(request,obs,0);
                    bool const allowed=principal==high&&value<=100;
                    auto const expected=!admitted?AuthStatus::unavailable:
                        allowed?AuthStatus::allowed_fixture:AuthStatus::denied;
                    check(result.status==expected,"rule lookup edit verdict");
                    check(allowed?result.request==request:!result.request,"rule lookup edit correlation");
                    check(owner.authorize(request,obs,0).status==(admitted?AuthStatus::stale:AuthStatus::unavailable),
                        "rule lookup replay");
                }
            }
        }
    }
    std::printf("THERMION_AUTH_API_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
