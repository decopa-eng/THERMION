#include "thm/mock_http_request.hpp"
#include "thm/mock_http_session.hpp"
#include "thm/mock_wifi.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* s){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr RequestPolicy policy{8,4,4};
constexpr auto ok=RequestResult::accepted,retired=RequestResult::retired,ignored=RequestResult::ignored;
constexpr HttpSessionView session(std::uint64_t link=1,std::uint64_t id=1,Tick deadline=20){
    return {HttpPhase::application_ready,HttpSessionIdentity{link,id},deadline,true,true,true,true};
}
constexpr RequestIdentity first{{1,1},1},second{{1,1},2};
constexpr std::array<std::uint8_t,2> a{1,2},b{3,4};
bool completed(MockHttpRequest& r,RequestIdentity id,HttpSessionView s,Tick t){
    return r.response(id,4,s,t)==ok&&r.append(id,0,a,s,t)==ok&&
        r.append(id,2,b,s,t)==ok&&r.complete(id,s,t)==ok;
}
void empty_retired(RequestView v){
    check(v.phase==RequestPhase::retiring&&v.cleanup_required,"retired ownership retained");
    check(!v.transport_completed&&!v.application_verdict&&!v.declared_size&&v.received==0&&!v.deadline,"retired data cleared");
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockHttpRequest>);
    MockHttpRequest r(policy);
    check(r.begin({},0)==RequestResult::unavailable,"no session");
    auto s=session();
    check(r.begin(s,0)==ok,"begin");
    auto v=r.observe(s,0);
    check(v.identity==first&&v.deadline==8&&v.cleanup_required,"identity and bounded lifetime");
    check(r.begin(s,0)==RequestResult::rejected,"single resource");
    check(r.response(first,4,s,0)==ok,"declared response");
    check(r.append(first,0,a,s,1)==ok,"first fragment");
    check(!r.copy_response(first,s,1),"no partial exposure");
    check(r.append(first,2,b,s,2)==ok,"second fragment");
    check(!r.copy_response(first,s,2),"length alone is not completion");
    check(r.complete(first,s,2)==ok,"explicit transport completion");
    v=r.observe(s,2);
    check(v.transport_completed&&!v.application_verdict,"transport not application decision");
    auto payload=r.copy_response(first,s,2);
    check(payload&&payload->identity==first&&payload->size==4&&
          payload->bytes[0]==1&&payload->bytes[1]==2&&payload->bytes[2]==3&&payload->bytes[3]==4,"complete copied payload");
    check(payload&&std::all_of(payload->bytes.begin()+4,payload->bytes.end(),[](auto x){return x==0;}),"unused tail zero");
    check(r.decide(first,ApplicationVerdict::rejected,s,3)==ok,"explicit application rejection");
    v=r.observe(s,3);
    check(v.transport_completed&&v.application_verdict==ApplicationVerdict::rejected,"separate result");
    check(!r.copy_response(first,s,3),"no payload after decision");
    r.cancel();r.cancel();empty_retired(r.observe(s,3));
    check(r.begin(s,3)==RequestResult::rejected,"no begin before ack");
    check(r.cleanup_complete(second,s,3)==ignored,"wrong ack");
    check(r.cleanup_complete(first,s,3)==ok,"release once");
    check(r.cleanup_complete(first,s,3)==ignored,"duplicate release");
    check(r.begin(s,3)==ok,"new request same session");
    check(r.append(first,0,a,s,3)==ignored,"old fragment");
    check(r.complete(first,s,3)==ignored,"old completion");
    check(r.response(second,0,s,3)==ok&&r.complete(second,s,3)==ok,"empty response");
    payload=r.copy_response(second,s,3);
    check(payload&&payload->size==0&&std::all_of(payload->bytes.begin(),payload->bytes.end(),[](auto x){return x==0;}),"previous body not retained");
    check(r.decide(second,ApplicationVerdict::accepted,s,3)==ok,"synthetic application acceptance");
    check(r.observe(s,3).application_verdict==ApplicationVerdict::accepted,"accepted outcome");
    check(r.decide(second,ApplicationVerdict::rejected,s,3)==retired,"contradictory second verdict retires");
    empty_retired(r.observe(s,3));
    for(unsigned scenario=0;scenario<8;++scenario){
        MockHttpRequest x(policy);check(x.begin(s,0)==ok,"negative setup");
        if(scenario==0)check(x.response(first,5,s,0)==retired,"oversize declared");
        else if(scenario==1)check(x.response(first,std::numeric_limits<std::size_t>::max(),s,0)==retired,"size max");
        else if(scenario==2)check(x.complete(first,s,0)==retired,"completion before response");
        else if(scenario==3)check(x.decide(first,ApplicationVerdict::accepted,s,0)==retired,"decision before completion");
        else {
            check(x.response(first,4,s,0)==ok,"negative response");
            if(scenario==4)check(x.append(first,std::numeric_limits<std::size_t>::max(),a,s,0)==retired,"offset max");
            if(scenario==5)check(x.append(first,0,{},s,0)==retired,"empty fragment");
            if(scenario==6){check(x.append(first,0,a,s,0)==ok,"partial");check(x.append(first,0,a,s,0)==retired,"duplicate fragment");}
            if(scenario==7){check(x.append(first,0,a,s,0)==ok,"partial");check(x.complete(first,s,0)==retired,"truncated response");}
        }
        empty_retired(x.observe(s,0));check(!x.copy_response(first,s,0),"no failed response exposure");
    }
    MockHttpRequest excess(policy);check(excess.begin(s,0)==ok&&excess.response(first,1,s,0)==ok,"excess setup");
    check(excess.append(first,0,a,s,0)==retired,"fragment over declared bound");
    MockHttpRequest unknown(policy);check(unknown.begin(s,0)==ok&&completed(unknown,first,s,0),"unknown verdict setup");
    check(unknown.decide(first,static_cast<ApplicationVerdict>(255),s,0)==retired,"unknown verdict");
    MockHttpRequest expired(policy);auto short_session=session(1,1,3);
    check(expired.begin(short_session,0)==ok&&expired.observe(short_session,0).deadline==3,"session clamps request");
    check(expired.response(first,4,short_session,3)==retired,"inclusive expiry");empty_retired(expired.observe(short_session,3));
    MockHttpRequest rotation(policy);check(rotation.begin(s,0)==ok&&completed(rotation,first,s,0),"rotation setup");
    auto newer=session(2,2,20);
    check(!rotation.copy_response(first,newer,1),"new session retires old completed response");
    empty_retired(rotation.observe(newer,1));
    check(rotation.cleanup_complete(first,newer,1)==ok,"rotated cleanup");
    check(rotation.begin(s,1)==RequestResult::unavailable,"stale session");
    check(rotation.begin(newer,1)==RequestResult::unavailable,"regressed observation invalidates same generation");
    check(rotation.begin(session(2,3),1)==ok,"strictly new session");
    MockHttpRequest renewed(policy);check(renewed.begin(s,0)==ok,"renew setup");
    auto altered=s;altered.deadline=21;
    check(renewed.response(first,4,altered,1)==retired,"same session deadline cannot mutate");
    MockHttpRequest lost(policy);check(lost.begin(s,0)==ok,"loss setup");
    check(lost.response(first,4,{},1)==retired,"loss retires");
    check(lost.cleanup_complete(first,s,1)==ok,"cleanup after loss");
    check(lost.begin(s,1)==RequestResult::unavailable,"lost generation not resurrected");
    MockHttpRequest clock(policy);check(clock.begin(s,2)==ok,"clock setup");
    check(clock.cleanup_complete(first,s,1)==ignored,"premature ack during regression");
    empty_retired(clock.observe(s,3));
    check(clock.cleanup_complete(first,s,3)==ok&&clock.observe(s,3).phase==RequestPhase::faulted,"fault cleanup");
    MockHttpRequest budget({1,1,0});check(budget.begin(s,0)==ok&&budget.response(first,0,s,0)==ok&&budget.complete(first,s,0)==ok,"zero-capacity policy");
    budget.cancel();check(budget.cleanup_complete(first,s,0)==ok&&budget.begin(s,0)==RequestResult::unavailable,"finite budget");
    constexpr auto max=std::numeric_limits<Tick>::max();
    MockHttpRequest overflow(policy);check(overflow.begin(session(1,1,max),max-1)==RequestResult::unavailable,"time overflow");
    check(!overflow.observe(session(1,1,max),max-1).cleanup_required,"no phantom ownership");
    for(auto p:{RequestPolicy{0,1,1},RequestPolicy{1,0,1},RequestPolicy{1,1,mock_response_capacity+1}}){
        MockHttpRequest invalid(p);check(invalid.begin(s,0)==RequestResult::unavailable,"invalid policy");
        check(invalid.observe(s,0).phase==RequestPhase::faulted,"invalid policy fault");
    }
    MockHttpRequest full({8,1,mock_response_capacity});
    std::array<std::uint8_t,mock_response_capacity> all{};all.fill(9);
    check(full.begin(s,0)==ok&&full.response(first,all.size(),s,0)==ok&&full.append(first,0,all,s,0)==ok&&full.complete(first,s,0)==ok,"exact capacity");
    payload=full.copy_response(first,s,0);check(payload&&payload->bytes==all&&payload->size==all.size(),"exact capacity copy");
    // Actual owners compose via current public observations only.
    MockWifi wifi({10,2,3,3});MockHttpSession http({42,20,3});MockHttpRequest request(policy);
    check(wifi.start(0)==LinkResult::accepted&&wifi.event({1,1,LinkEventKind::associated},0)==LinkResult::accepted&&wifi.event({1,2,LinkEventKind::ip_ready},0)==LinkResult::accepted,"live wifi");
    auto live=[&](Tick t){return http.observe(wifi.view().link_token,t);};
    check(http.begin(wifi.view().link_token,0)==HttpResult::accepted,"live http");
    check(request.begin(live(0),0)==RequestResult::unavailable,"connecting not ready");
    check(http.event({{1,1},1,HttpEventKind::connected},wifi.view().link_token,0)==HttpResult::accepted,"live connected");
    check(http.event({{1,1},2,HttpEventKind::trust_result,PeerVerdict::verified,42},wifi.view().link_token,0)==HttpResult::accepted,"live trust");
    check(http.event({{1,1},3,HttpEventKind::application_ready},wifi.view().link_token,0)==HttpResult::accepted,"live app");
    check(request.begin(live(0),0)==ok&&completed(request,first,live(0),0),"live response");
    wifi.notify_loss();empty_retired(request.observe(live(1),1));
    check(request.decide(first,ApplicationVerdict::accepted,live(1),1)!=ok,"loss prevents application decision");
    check(request.cleanup_complete(first,live(1),1)==ok,"live request cleanup");
    // Exhaustive two-fragment partitions of every admissible response length.
    // Distinct bytes detect offset, overlap, ordering and unused-tail errors.
    std::array<std::uint8_t,mock_response_capacity> pattern{};
    for(std::size_t i=0;i<pattern.size();++i)pattern[i]=static_cast<std::uint8_t>(i+1);
    unsigned partitions{};
    for(std::size_t n=0;n<=pattern.size();++n){
        for(std::size_t split=0;split<=n;++split){
            MockHttpRequest x({8,1,mock_response_capacity});
            check(x.begin(s,0)==ok&&x.response(first,n,s,0)==ok,"partition setup");
            std::span<std::uint8_t const> bytes(pattern);
            if(split)check(x.append(first,0,bytes.first(split),s,0)==ok,"partition prefix");
            if(split<n)check(x.append(first,split,bytes.subspan(split,n-split),s,0)==ok,"partition suffix");
            check(!x.copy_response(first,s,0),"partition not exposed before completion");
            check(x.complete(first,s,0)==ok,"partition completion");
            auto copy=x.copy_response(first,s,0);
            check(copy&&copy->size==n&&
                std::equal(copy->bytes.begin(),copy->bytes.begin()+static_cast<std::ptrdiff_t>(n),pattern.begin())&&
                std::all_of(copy->bytes.begin()+static_cast<std::ptrdiff_t>(n),copy->bytes.end(),[](auto q){return q==0;}),
                "partition content and tail");
            ++partitions;
        }
    }
    check(partitions==2145,"complete partition inventory");
    MockHttpRequest bytewise({8,1,mock_response_capacity});
    check(bytewise.begin(s,0)==ok&&bytewise.response(first,pattern.size(),s,0)==ok,"bytewise setup");
    for(std::size_t i=0;i<pattern.size();++i)
        check(bytewise.append(first,i,std::span<std::uint8_t const>(pattern).subspan(i,1),s,0)==ok,"single byte fragment");
    check(bytewise.complete(first,s,0)==ok,"bytewise complete");
    auto bytecopy=bytewise.copy_response(first,s,0);
    check(bytecopy&&bytecopy->bytes==pattern,"bytewise exact content");
    MockHttpRequest duplicate_header(policy);check(duplicate_header.begin(s,0)==ok&&duplicate_header.response(first,4,s,0)==ok,"duplicate header setup");
    check(duplicate_header.response(first,4,s,0)==retired,"duplicate header retires");
    MockHttpRequest duplicate_completion(policy);check(duplicate_completion.begin(s,0)==ok&&completed(duplicate_completion,first,s,0),"duplicate completion setup");
    check(duplicate_completion.complete(first,s,0)==retired,"duplicate completion retires");
    MockHttpRequest local_timeout(policy);check(local_timeout.begin(s,0)==ok,"request timeout setup");
    check(local_timeout.response(first,4,s,8)==retired,"request timeout before session expiry");
    empty_retired(local_timeout.observe(s,8));
    MockHttpRequest early_ack(policy);check(early_ack.begin(s,0)==ok,"early cleanup setup");
    check(early_ack.cleanup_complete(first,s,0)==ignored&&early_ack.observe(s,0).cleanup_required,"early cleanup cannot release");
    check(early_ack.response(first,4,s,0)==ok,"still owns request");
    early_ack.cancel();
    check(early_ack.append(first,0,a,s,0)==ignored&&early_ack.cleanup_complete(first,s,0)==ok,"cancelled fragment cannot revive");
    // Caller-owned copies are historical and cannot be revoked by the owner.
    MockHttpRequest copied(policy);check(copied.begin(s,0)==ok&&completed(copied,first,s,0),"copy setup");
    auto history=copied.copy_response(first,s,0);
    check(copied.decide(first,ApplicationVerdict::accepted,s,0)==ok,"body consumed");
    check(!copied.copy_response(first,s,0)&&history&&history->bytes[0]==1,"historical copy not a live lease");
    // Private byte counters and high-water scope must not truncate
    // public size, offset or identity before validation.
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    auto wide_session=session(wide,wide,20);
    constexpr RequestIdentity wide_id{{wide,wide},1};
    MockHttpRequest compact({8,2,mock_response_capacity});
    check(compact.begin(wide_session,0)==ok&&compact.observe(wide_session,0).identity==wide_id,"wide session reconstructed");
    check(compact.response(first,4,wide_session,0)==ignored,"narrow identity not aliased");
    check(compact.response(wide_id,pattern.size(),wide_session,0)==ok&&
          compact.append(wide_id,0,pattern,wide_session,0)==ok&&compact.complete(wide_id,wide_session,0)==ok,"wide exact capacity");
    auto wide_copy=compact.copy_response(wide_id,wide_session,0);
    check(wide_copy&&wide_copy->identity==wide_id&&wide_copy->size==pattern.size()&&wide_copy->bytes==pattern,"public full-width copy");
    auto changed=session(wide+1,wide+1,20);
    check(compact.observe(changed,1).phase==RequestPhase::retiring,"rotation retains old ownership");
    check(compact.cleanup_complete({{wide+1,wide+1},1},changed,1)==ignored,"new observation not old ownership");
    check(compact.cleanup_complete(wide_id,changed,1)==ok&&compact.begin(changed,1)==ok,"matching old cleanup then new begin");
    constexpr RequestIdentity newer_id{{wide+1,wide+1},2};
    check(compact.observe(changed,1).identity==newer_id,"new identity");
    check(compact.response(newer_id,256,changed,1)==retired,"length cannot truncate to zero");
    MockHttpRequest offset_limit(policy);check(offset_limit.begin(s,0)==ok&&offset_limit.response(first,4,s,0)==ok,"offset setup");
    check(offset_limit.append(first,256,a,s,0)==retired,"offset cannot truncate");
    MockHttpRequest zero_bound({8,1,0});
    check(zero_bound.begin(s,0)==ok&&zero_bound.response(first,0,s,0)==ok&&zero_bound.complete(first,s,0)==ok,"zero declared size remains engaged");
    auto zero_copy=zero_bound.copy_response(first,s,0);
    check(zero_copy&&zero_copy->size==0,"zero response preserved");
    MockHttpRequest returned({8,1,mock_response_capacity});
    check(returned.begin(s,0)==ok&&returned.response(first,pattern.size(),s,0)==ok&&
          returned.append(first,0,pattern,s,0)==ok&&returned.complete(first,s,0)==ok,"return storage setup");
    auto saved=returned.copy_response(first,s,0),again=returned.copy_response(first,s,0);
    check(saved&&again&&saved->identity==first&&again->identity==first&&saved->bytes==pattern&&again->bytes==pattern,"repeat independent full copies");
    check(returned.decide(first,ApplicationVerdict::accepted,s,0)==ok&&!returned.copy_response(first,s,0),"decision blocks later copy");
    check(saved&&again&&saved->bytes==pattern&&again->bytes==pattern,"historical copies intact");
    // A full nonzero response must not leak through reuse of the same
    // owner, including after timeout, partial cancellation or session rotation.
    std::span<std::uint8_t const> full_pattern(pattern);
    for(std::size_t n=0;n<=pattern.size();++n){
        for(unsigned mode=0;mode<5;++mode){
            MockHttpRequest x({8,2,mock_response_capacity});
            check(x.begin(s,0)==ok&&x.response(first,pattern.size(),s,0)==ok,"reuse setup");
            check(x.append(first,0,full_pattern,s,0)==ok,"reuse full bytes");
            std::optional<ResponseCopy> historical;
            if(mode!=2){
                check(x.complete(first,s,0)==ok,"reuse complete");
                historical=x.copy_response(first,s,0);
                check(historical&&historical->identity==first&&historical->bytes==pattern,
                      "reuse historical full body");
            }else{
                check(!x.copy_response(first,s,0),"reuse uncompleted body hidden");
            }
            auto current=s;
            Tick tick=0;
            if(mode<2){
                auto const verdict=mode==0?ApplicationVerdict::accepted:ApplicationVerdict::rejected;
                check(x.decide(first,verdict,s,0)==ok,"reuse decision");
                check(!x.copy_response(first,s,0)&&x.observe(s,0).application_verdict==verdict,
                      "reuse decision closes exposure");
                x.cancel();
            }else if(mode==2){
                x.cancel();
                check(!x.copy_response(first,s,0),"reuse cancellation hides partial");
            }else if(mode==3){
                tick=8;
                check(!x.copy_response(first,s,tick),"reuse inclusive timeout");
            }else{
                current=session(2,2,20);
                check(!x.copy_response(first,current,0),"reuse rotated session");
            }
            empty_retired(x.observe(current,tick));
            RequestIdentity const next{*current.identity,2};
            check(x.begin(current,tick)==RequestResult::rejected,"reuse cannot bypass cleanup");
            check(x.cleanup_complete(next,current,tick)==ignored,"reuse wrong cleanup identity");
            check(x.cleanup_complete(first,current,tick)==ok,"reuse exact cleanup");
            check(x.cleanup_complete(first,current,tick)==ignored,"reuse duplicate cleanup");
            check(x.begin(current,tick)==ok&&x.observe(current,tick).identity==next,"reuse new request");
            check(x.response(first,n,current,tick)==ignored,"reuse stale header");
            check(x.response(next,n,current,tick)==ok,"reuse current header");
            if(n)check(x.append(next,0,full_pattern.first(n),current,tick)==ok,"reuse current bytes");
            check(!x.copy_response(next,current,tick),"reuse not exposed before completion");
            check(x.complete(next,current,tick)==ok,"reuse explicit completion");
            std::array<std::uint8_t,mock_response_capacity> expected{};
            std::copy_n(pattern.begin(),n,expected.begin());
            auto const fresh=x.copy_response(next,current,tick);
            check(fresh&&fresh->identity==next&&fresh->size==n&&fresh->bytes==expected,"reuse full array");
            check(!x.copy_response(first,current,tick),"reuse old identity unavailable");
            if(mode!=2)check(historical&&historical->bytes==pattern,"reuse historical copy independent");
        }
    }
    std::printf("THERMION_HTTP_REQUEST_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
