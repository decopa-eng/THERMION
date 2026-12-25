#include "web_lifecycle.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
static_assert(!std::is_copy_constructible_v<WebPreviewLifecycle>);
static_assert(!std::is_move_constructible_v<WebPreviewLifecycle>);
int main(){
    unsigned checks=0,failed=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failed;std::printf("FAIL %s\n",label);}};
    using A=WebAdmission;using H=WebHeaderCommit;using E=WebLifecycleEnd;
    constexpr auto yes=A::admitted;
    constexpr WebTransferScope scope{7,9},other{7,10},foreign{8,9};
    auto obs=[&](std::uint64_t t,A a=A::admitted,WebTransferScope s=WebTransferScope{7,9}){return WebTransferObservation{s,t,a};};
    auto get=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"gzip"});
    auto head=plan_web_preview({yes,WebMethod::head,WebRoute::preview,true,"gzip"});
    auto rejected=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"br"});
    for(auto s:{WebTransferScope{},WebTransferScope{1,0},WebTransferScope{0,1}}){
        WebPreviewLifecycle c(get,H::confirmed,obs(0,yes,s),{100,10});
        check(c.end()==E::faulted&&c.offer(obs(0,yes,s),1).offer.bytes.empty(),"invalid scope");
    }
    for(auto b:{WebTransferBudget{},WebTransferBudget{0,10},WebTransferBudget{100,0}}){
        WebPreviewLifecycle c(get,H::confirmed,obs(0),b);
        check(c.end()==E::faulted&&!c.poll(obs(0)),"invalid budget");
    }
    for(auto h:{H::unconfirmed,static_cast<H>(255)}){
        WebPreviewLifecycle c(get,h,obs(0),{100,10});
        check(c.end()==E::faulted,"invalid header");
    }
    for(auto a:{A::denied,static_cast<A>(255)}){
        WebPreviewLifecycle c(get,H::confirmed,obs(0,a),{100,10});
        check(c.end()==E::cancelled,"initial admission");
    }
    for(auto const& p:{head,rejected}){
        WebPreviewLifecycle c(p,H::confirmed,obs(0),{100,10});
        check(c.end()==E::complete&&!c.poll(obs(100))&&c.acknowledged()==0,"bodyless");
        c.cancel(scope);check(c.end()==E::complete,"terminal immutable");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(5),{100,10});
        auto first=c.offer(obs(6),512);
        check(first.scope==scope&&!first.offer.bytes.empty(),"scoped offer");
        for(auto s:{other,foreign,WebTransferScope{}}){
            check(!c.poll(obs(1000,A::denied,s)),"foreign poll");
            check(c.offer(obs(1000,yes,s),1).offer.bytes.empty(),"foreign offer");
            check(!c.acknowledge(obs(1000,yes,s),first.offer.ticket,1),"foreign ack");
            c.cancel(s);check(c.end()==E::none&&c.acknowledged()==0,"foreign no mutation");
        }
        check(c.acknowledge(obs(7),first.offer.ticket,2)&&c.acknowledged()==2,"valid ack");
        check(c.poll(obs(16)),"just before idle");
        check(!c.poll(obs(17))&&c.end()==E::idle_expired,"exact idle expiry");
        check(c.offer(obs(18),512).offer.bytes.empty(),"no resurrection");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{100,10});
        auto a=c.offer(obs(9),512);
        check(c.acknowledge(obs(9),a.offer.ticket,0),"zero write");
        check(!c.poll(obs(10))&&c.end()==E::idle_expired,"zero no progress");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{20,10});
        for(std::uint64_t t:{9U,18U}){
            auto a=c.offer(obs(t),512);
            check(c.acknowledge(obs(t),a.offer.ticket,1),"progress refresh");
        }
        check(c.poll(obs(19)),"before lifetime");
        check(!c.poll(obs(20))&&c.end()==E::lifetime_expired,"lifetime not extended");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{10,10});
        check(!c.poll(obs(10))&&c.end()==E::lifetime_expired,"simultaneous expiry precedence");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{100,10});
        auto a=c.offer(obs(1),512);
        check(!c.acknowledge(obs(10),a.offer.ticket,1)&&c.end()==E::idle_expired&&c.acknowledged()==0,"late ack rejected");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(5),{100,10});
        check(c.poll(obs(6)),"advance clock");
        check(!c.poll(obs(5))&&c.end()==E::faulted,"clock regression");
    }
    {
        constexpr auto max=std::numeric_limits<std::uint64_t>::max();
        WebPreviewLifecycle c(get,H::confirmed,obs(max-5),{10,10});
        check(c.poll(obs(max)),"no overflow near maximum");
        check(!c.poll(obs(0))&&c.end()==E::faulted,"wrap rejected");
        WebPreviewLifecycle d(get,H::confirmed,obs(max-5),{5,10});
        check(!d.poll(obs(max))&&d.end()==E::lifetime_expired,"exact max expiry");
    }
    for(auto a:{A::denied,static_cast<A>(255)}){
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{100,10});
        auto o=c.offer(obs(1),512);
        check(!c.acknowledge(obs(2,a),o.offer.ticket,1)&&c.end()==E::cancelled&&c.acknowledged()==0,"revoked outstanding");
        check(!c.poll(obs(3)),"no re-admit");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{100,10});
        auto a=c.offer(obs(1),512);
        check(!c.acknowledge(obs(2),a.offer.ticket+1,1)&&c.end()==E::faulted,"ticket fault propagation");
        c.cancel(scope);check(c.end()==E::faulted,"fault stable");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{100,10});
        auto a=c.offer(obs(1),512);
        c.cancel(scope);c.cancel(scope);
        check(!c.acknowledge(obs(2),a.offer.ticket,1)&&c.end()==E::cancelled,"explicit cancellation");
    }
    {
        WebPreviewLifecycle c(get,H::confirmed,obs(0),{100,10});
        std::uint64_t t=0;
        while(c.acknowledged()<get.content_length()){
            auto a=c.offer(obs(++t),512);
            if(a.offer.bytes.empty()){check(false,"completion offer");break;}
            check(a.scope==scope,"completion scope");
            bool ok=c.acknowledge(obs(t),a.offer.ticket,a.offer.bytes.size());
            check(ok,"completion ack");if(!ok)break;
        }
        check(c.end()==E::complete&&c.acknowledged()==get.content_length(),"complete");
        check(!c.poll(obs(1000))&&c.end()==E::complete,"complete not expired");
    }
    std::printf("THERMION_WEB_LIFECYCLE_CHECKS %u/%u\n",checks-failed,checks);
    return failed?1:0;
}
