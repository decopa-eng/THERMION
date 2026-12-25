#include "web_session.hpp"
#include "web_sdk_result.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm;
using P=WebSessionPhase;using R=WebProviderRelease;
static_assert(!std::is_copy_constructible_v<WebSessionLedger<2>>);
static_assert(!std::is_move_constructible_v<WebSessionLedger<2>>);
namespace {
struct Fake {
    WebSessionLedger<1> ledger;
    WebSessionLease lease{};
    unsigned sends{},releases{};
    bool synchronous{};
    static bool guard(void* p,WebTransferScope s) noexcept {
        auto& f=*static_cast<Fake*>(p);
        return s==f.lease.scope&&f.ledger.live(f.lease);
    }
    static WebRawWrite send(void* p,WebTransferScope s,std::span<std::byte const> b) noexcept {
        auto& f=*static_cast<Fake*>(p);
        if(!guard(p,s))return {};
        ++f.sends;
        return classify_httpd_send(static_cast<int>(b.size()),b.size());
    }
    static R release(void* p,WebTransferScope s,WebClose) noexcept {
        auto& f=*static_cast<Fake*>(p);
        if(s!=f.lease.scope)return R::failed;
        if(f.synchronous){
            if(!f.ledger.begin_handler_exit(f.lease))return R::failed;
            ++f.releases;return R::deferred;
        }
        if(!f.ledger.begin_close(f.lease))return R::failed;
        ++f.releases;
        auto r=classify_httpd_trigger_close(0);
        return f.ledger.record_close_result(f.lease,r)?r:R::failed;
    }
};
}
int main(){
    unsigned checks=0,failed=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failed;std::printf("FAIL %s\n",label);}};
    {
        WebSessionLedger<2> l;
        check(!l.claim(-1).valid()&&l.high_water()==0,"invalid fd");
        auto a=l.claim(0),b=l.claim(5);
        check(a.valid()&&b.valid()&&a.scope!=b.scope&&l.high_water()==2,"unique scopes");
        check(l.live(a)&&l.live(b),"both live");
        check(!l.claim(0).valid()&&!l.claim(6).valid()&&l.high_water()==2,"duplicate or capacity");
        auto wrong=a;wrong.fd=b.fd;
        check(!l.live(wrong)&&!l.begin_close(wrong)&&!l.observe_closed(wrong),"cross fd scope");
        wrong=a;++wrong.scope.request;
        check(!l.live(wrong)&&!l.observe_closed(wrong),"foreign request");
        check(!l.record_close_result(a,R::deferred)&&!l.observe_drained(a),"out of order");
        check(l.begin_close(a)&&!l.live(a)&&l.live(b),"close revokes live");
        check(!l.begin_close(a)&&!l.claim(a.fd).valid(),"no repeat or reuse");
        check(l.record_close_result(a,R::deferred)&&l.phase(a)==P::awaiting_close,"deferred");
        check(!l.record_close_result(a,R::confirmed)&&!l.observe_drained(a),"no false close");
        check(l.observe_closed(a)&&l.phase(a)==P::closed_waiting_drain,"closed witness");
        check(!l.observe_closed(a)&&!l.claim(a.fd).valid(),"close alone insufficient");
        check(l.observe_drained(a)&&l.phase(a)==P::absent,"drain release");
        auto c=l.claim(0);
        check(c.valid()&&c.scope!=a.scope&&c.scope!=b.scope&&l.high_water()==3,"fd reused new generation");
        check(!l.begin_close(a)&&!l.record_close_result(a,R::deferred)&&!l.observe_closed(a)&&!l.observe_drained(a)&&l.live(c),"stale events harmless");
        check(l.observe_closed(b)&&!l.live(b)&&l.observe_drained(b),"peer close then drain");
        check(l.live(c),"other session unaffected");
    }
    for(auto r:{R::failed,R::none,R::confirmed,static_cast<R>(255)}){
        WebSessionLedger<1> l;auto a=l.claim(7);
        check(l.begin_close(a)&&l.record_close_result(a,r)&&l.phase(a)==P::quarantined,"bad close quarantined");
        check(!l.live(a)&&!l.claim(7).valid()&&!l.claim(8).valid()&&!l.observe_drained(a),"quarantine retained");
        check(l.observe_closed(a)&&l.observe_drained(a)&&l.claim(8).valid(),"actual witnesses recover");
    }
    {
        WebSessionLedger<1> l(std::numeric_limits<std::uint64_t>::max()-1U);
        auto a=l.claim(1);
        check(a.valid()&&a.scope.connection==std::numeric_limits<std::uint64_t>::max(),"last generation");
        check(l.observe_closed(a)&&l.observe_drained(a),"last drain");
        check(!l.claim(1).valid()&&l.high_water()==std::numeric_limits<std::uint64_t>::max(),"no wrap");
    }
    {
        WebSessionLedger<1> l;auto a=l.claim(9);
        check(l.begin_close(a)&&l.observe_closed(a),"closure before initiation result");
        check(!l.record_close_result(a,R::deferred)&&!l.claim(9).valid(),"late result cannot resurrect");
        check(l.observe_drained(a)&&l.claim(9).valid(),"drain before reuse");
    }
    {
        Fake f;f.lease=f.ledger.claim(5);
        auto plan=plan_web_preview({WebAdmission::admitted,WebMethod::head,WebRoute::preview,true,"gzip"});
        WebPreviewProvider provider({&f,Fake::guard,Fake::send,Fake::release},f.lease.scope);
        WebTransferObservation o{f.lease.scope,0,WebAdmission::admitted};
        WebPreviewTransport transport(provider.bind(),plan,o,{100,10});
        check(transport.step(o)==WebStep::terminal&&transport.end()==WebLifecycleEnd::complete,"HEAD integration");
        check(f.sends==1&&f.releases==1&&transport.cleanup()==WebCleanup::failed,"deferred not released");
        check(f.ledger.phase(f.lease)==P::awaiting_close&&!f.ledger.claim(5).valid(),"owned while pending");
        check(f.ledger.observe_closed(f.lease)&&!f.ledger.claim(5).valid(),"closed but not drained");
        check(f.ledger.observe_drained(f.lease)&&f.ledger.claim(5).valid(),"reusable after witnesses");
    }
    {
        WebSessionLedger<1> l;auto a=l.claim(4);
        check(l.begin_handler_exit(a)&&l.phase(a)==P::awaiting_handler_teardown&&!l.live(a),"handler exit revokes");
        check(!l.begin_handler_exit(a)&&!l.begin_close(a)&&!l.record_close_result(a,R::deferred),"no mixed close");
        check(!l.observe_drained(a)&&!l.claim(4).valid(),"intent not closure");
        check(l.observe_teardown_entered(a)&&l.phase(a)==P::teardown_entered,"callback entry");
        check(!l.observe_teardown_entered(a)&&!l.observe_drained(a)&&!l.claim(4).valid(),"callback not closure");
        check(!l.record_close_result(a,R::confirmed)&&!l.live(a),"late result ignored");
        check(l.observe_closed(a)&&!l.claim(4).valid(),"closed not drained");
        check(!l.observe_teardown_entered(a)&&l.observe_drained(a),"no regression");
        auto b=l.claim(4);
        check(b.valid()&&b.scope!=a.scope&&!l.observe_teardown_entered(a)&&l.live(b),"old callback ignored");
    }
    {
        WebSessionLedger<1> l;auto a=l.claim(2);
        check(l.observe_teardown_entered(a)&&!l.live(a),"peer teardown revokes");
        check(!l.begin_close(a)&&!l.begin_handler_exit(a)&&!l.observe_drained(a),"peer cannot initiate");
        check(l.observe_closed(a)&&l.observe_drained(a),"peer witnesses");
    }
    {
        WebSessionLedger<1> l;auto a=l.claim(3);
        check(l.begin_close(a)&&l.observe_teardown_entered(a),"async callback before result");
        check(!l.record_close_result(a,R::deferred)&&!l.observe_drained(a),"late result not proof");
        check(l.observe_closed(a)&&l.observe_drained(a),"async witnesses");
    }
    for(bool abort:{false,true}){
        Fake f;f.synchronous=true;f.lease=f.ledger.claim(5);
        auto const plan=plan_web_preview({WebAdmission::admitted,WebMethod::head,WebRoute::preview,true,"gzip"});
        WebPreviewProvider provider({&f,Fake::guard,Fake::send,Fake::release},f.lease.scope);
        WebTransferObservation o{f.lease.scope,0,WebAdmission::admitted};
        WebPreviewTransport transport(provider.bind(),plan,o,{100,10});
        if(abort)transport.cancel(o.scope);
        else check(transport.step(o)==WebStep::terminal,"synchronous HEAD terminal");
        check(transport.end()==(abort?WebLifecycleEnd::cancelled:WebLifecycleEnd::complete),"distinct response outcome");
        check(f.sends==(abort?0U:1U)&&f.releases==1&&transport.cleanup()==WebCleanup::failed,"exit intent not released");
        check(f.ledger.phase(f.lease)==P::awaiting_handler_teardown&&!f.ledger.live(f.lease),"handler exit ownership");
        check(transport.step(o)==WebStep::ignored&&!f.ledger.claim(5).valid(),"no further sends or reuse");
        check(f.ledger.observe_teardown_entered(f.lease)&&!f.ledger.observe_drained(f.lease),"callback alone insufficient");
        check(f.ledger.observe_closed(f.lease)&&f.ledger.observe_drained(f.lease)&&f.ledger.claim(5).valid(),"witnessed reuse");
    }
    {
        using Ctx=WebSessionContext;
        WebSessionLedger<2> l;auto a=l.claim(4),b=l.claim(5);
        check(l.live(a)&&!l.context_live(a)&&l.context_state(a)==Ctx::none,"unattached fixture only");
        auto* ap=l.begin_context_attach(a);auto* bp=l.begin_context_attach(b);
        check(ap&&bp&&ap!=bp,"distinct stable context addresses");
        check(!l.live(a)&&!l.context_live(a)&&l.context_state(a)==Ctx::pending,"pending no writes");
        check(!l.begin_context_attach(a)&&!l.observe_context_released(a,bp),"duplicate or foreign context");
        check(l.confirm_context_attach(a,ap)&&l.context_live(a)&&l.live(a),"exact readback");
        check(!l.confirm_context_attach(a,ap)&&!l.confirm_context_attach(b,ap),"readback mismatch");
        check(l.phase(b)==P::quarantined&&l.context_state(b)==Ctx::uncertain&&!l.live(b),"uncertain quarantine");
        check(l.observe_closed(b)&&!l.observe_drained(b),"uncertain context pins slot");
        check(l.observe_context_released(b,bp)&&l.observe_drained(b),"context release after closure");
        check(l.observe_context_released(a,ap)&&!l.live(a)&&l.phase(a)==P::quarantined,"replacement revokes");
        check(!l.observe_context_released(a,ap)&&!l.observe_drained(a)&&!l.claim(4).valid(),"release not closure");
        check(l.observe_closed(a)&&l.observe_drained(a),"independent closure and drain");
        auto c=l.claim(4);auto* cp=l.begin_context_attach(c);
        check(c.valid()&&cp&&c.scope!=a.scope,"new generation");
        check(!l.observe_context_released(a,ap)&&!l.confirm_context_attach(a,ap),"old lease rejected");
        check(l.confirm_context_attach(c,cp)&&l.context_live(c),"new context unaffected");
        check(l.begin_handler_exit(c)&&l.observe_teardown_entered(c),"handler teardown");
        check(l.observe_context_released(c,cp)&&l.phase(c)==P::teardown_entered,"callback is not closed");
        check(!l.observe_drained(c)&&l.observe_closed(c)&&l.observe_drained(c),"drain follows closure");
    }
    {
        WebSessionLedger<1> l;auto a=l.claim(6);
        auto* p=l.begin_context_attach(a);
        check(p&&!l.confirm_context_attach(a,nullptr),"null readback fails");
        check(l.observe_closed(a)&&!l.observe_drained(a)&&!l.claim(6).valid(),"uncertain not reusable");
        check(l.observe_context_released(a,p)&&l.observe_drained(a),"authenticated detach and drain");
    }
    {
        WebSessionLedger<1> l;auto a=l.claim(8);
        auto* p=l.begin_context_attach(a);
        check(p&&l.observe_context_released(a,p),"release during attach");
        check(!l.confirm_context_attach(a,p)&&!l.context_live(a),"late readback not resurrection");
        check(l.observe_closed(a)&&l.observe_drained(a),"released pending context cleanup");
    }
    std::printf("THERMION_WEB_SESSION_CHECKS %u/%u\n",checks-failed,checks);
    return failed?1:0;
}
