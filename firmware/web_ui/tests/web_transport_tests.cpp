#include "web_transport.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
static_assert(!std::is_copy_constructible_v<WebPreviewTransport>);
static_assert(!std::is_move_constructible_v<WebPreviewTransport>);
namespace {
using A=WebAdmission;using E=WebLifecycleEnd;using C=WebCleanup;using S=WebStep;
constexpr WebTransferScope scope{11,22},foreign{11,23};
constexpr auto yes=A::admitted;
WebTransferObservation obs(std::uint64_t t,A a=yes,WebTransferScope s=scope){return {s,t,a};}
struct Fake {
    unsigned headers{},writes{},closes{};
    bool close_ok{true},valid{true};
    WebIo header_result{WebIo::committed};
    WebBodyWrite write_result{WebIo::committed,1};
    WebClose disposition{WebClose::aborted};
    std::span<std::uint8_t const> expected{};
    std::size_t offset{},limit{};
    unsigned status{};
    static WebIo send_headers(void* p,WebTransferScope s,WebPreviewPlan const& plan) noexcept {
        auto& f=*static_cast<Fake*>(p);++f.headers;f.valid=f.valid&&s==scope&&f.writes==0;
        f.status=plan.status();return f.header_result;
    }
    static WebBodyWrite send_body(void* p,WebTransferScope s,std::span<std::uint8_t const> bytes) noexcept {
        auto& f=*static_cast<Fake*>(p);++f.writes;
        f.valid=f.valid&&s==scope&&f.headers>0&&!bytes.empty()&&bytes.size()<=512&&
            f.offset<=f.expected.size()&&bytes.size()<=f.expected.size()-f.offset&&
            bytes.data()==f.expected.data()+f.offset;
        auto r=f.write_result;
        if(f.limit&&r.result==WebIo::committed)r.bytes=bytes.size()<f.limit?bytes.size():f.limit;
        if(r.result==WebIo::committed&&r.bytes<=bytes.size())f.offset+=r.bytes;
        return r;
    }
    static bool close(void* p,WebTransferScope s,WebClose d) noexcept {
        auto& f=*static_cast<Fake*>(p);++f.closes;f.valid=f.valid&&s==scope;
        f.disposition=d;return f.close_ok;
    }
    WebTransportPort port() noexcept {return {this,send_headers,send_body,close};}
};
}
int main(){
    unsigned checks=0,failed=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failed;std::printf("FAIL %s\n",label);}};
    auto get=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"gzip"});
    auto head=plan_web_preview({yes,WebMethod::head,WebRoute::preview,true,"gzip"});
    auto rejected=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"br"});
    auto body=web_asset_representation().body;
    for(auto const& p:{head,rejected}){
        Fake f;WebPreviewTransport t(f.port(),p,obs(0),{100,10});
        check(t.step(obs(0))==S::terminal&&t.end()==E::complete,"bodyless");
        check(f.headers==1&&f.status==p.status()&&f.writes==0&&f.closes==1,"bodyless callbacks");
        check(t.cleanup()==C::released&&f.disposition==WebClose::completed&&f.valid,"bodyless close");
        check(t.step(obs(100))==S::ignored,"terminal stable");
    }
    for(std::size_t limit:{1U,73U,512U}){
        Fake f;f.expected=body;f.limit=limit;
        WebPreviewTransport t(f.port(),get,obs(0),{10000,100});
        check(t.step(obs(0))==S::progressed&&f.writes==0&&f.closes==0,"header first");
        std::uint64_t tick=0;
        while(t.end()==E::none&&tick<10000){
            auto s=t.step(obs(++tick));check(s==S::progressed||s==S::terminal,"write step");
            check(f.valid&&t.acknowledged()==f.offset,"exact borrowed progress");
        }
        check(t.end()==E::complete&&t.acknowledged()==body.size(),"full transfer");
        check(f.headers==1&&f.closes==1&&f.disposition==WebClose::completed&&t.cleanup()==C::released,"complete cleanup");
        t.cancel(scope);check(f.closes==1&&t.step(obs(tick))==S::ignored,"no duplicate cleanup");
    }
    {
        Fake f;f.header_result=WebIo::blocked;f.expected=body;
        WebPreviewTransport t(f.port(),get,obs(0),{100,10});
        check(t.step(obs(1))==S::blocked&&f.writes==0,"header backpressure");
        f.header_result=WebIo::committed;
        check(t.step(obs(9))==S::progressed&&f.headers==2,"header retry");
        check(t.step(obs(10))==S::terminal&&t.end()==E::idle_expired&&f.writes==0,"header does not reset idle");
        check(f.closes==1&&f.disposition==WebClose::aborted,"header timeout cleanup");
    }
    {
        Fake f;f.expected=body;f.write_result={WebIo::blocked,0};
        WebPreviewTransport t(f.port(),get,obs(0),{100,10});
        check(t.step(obs(0))==S::progressed,"header");
        check(t.step(obs(9))==S::blocked&&t.acknowledged()==0,"body backpressure");
        check(t.step(obs(10))==S::terminal&&t.end()==E::idle_expired&&f.writes==1,"no write at expiry");
    }
    for(auto r:{WebIo::failed,static_cast<WebIo>(255)}){
        Fake f;f.header_result=r;
        WebPreviewTransport t(f.port(),get,obs(0),{100,10});
        check(t.step(obs(0))==S::terminal&&t.end()==E::faulted&&f.writes==0,"header failure");
        check(f.closes==1&&f.disposition==WebClose::aborted,"header failure close");
    }
    for(auto r:{WebBodyWrite{WebIo::failed,0},WebBodyWrite{WebIo::failed,1},
        WebBodyWrite{WebIo::blocked,1},WebBodyWrite{WebIo::committed,0},
        WebBodyWrite{WebIo::committed,513},WebBodyWrite{static_cast<WebIo>(255),0}}){
        Fake f;f.expected=body;f.write_result=r;
        WebPreviewTransport t(f.port(),get,obs(0),{100,10});
        check(t.step(obs(0))==S::progressed,"header before fault");
        check(t.step(obs(1))==S::terminal&&t.end()==E::faulted&&t.acknowledged()==0,"invalid body result");
        check(f.closes==1&&f.disposition==WebClose::aborted&&t.cleanup()==C::released,"body failure close");
        check(t.step(obs(2))==S::ignored&&f.writes==1,"no ambiguous retry");
    }
    {
        Fake f;f.expected=body;
        WebPreviewTransport t(f.port(),get,obs(5),{100,10});
        check(t.step(obs(1000,A::denied,foreign))==S::ignored,"foreign observation");
        t.cancel(foreign);check(f.closes==0&&f.headers==0,"foreign cancel");
        check(t.step(obs(6))==S::progressed,"owner header");
        check(t.step(obs(7))==S::progressed&&t.acknowledged()==1,"owner write");
        check(t.step(obs(8,A::denied))==S::terminal&&t.end()==E::cancelled&&f.writes==1,"revocation");
        check(f.closes==1&&f.disposition==WebClose::aborted,"revocation close");
    }
    {
        Fake f;f.expected=body;WebPreviewTransport t(f.port(),get,obs(5),{100,10});
        check(t.step(obs(6))==S::progressed,"clock forward");
        check(t.step(obs(5))==S::terminal&&t.end()==E::faulted&&f.writes==0,"clock regression");
    }
    {
        Fake f;f.expected=body;WebPreviewTransport t(f.port(),get,obs(0),{10,100});
        check(t.step(obs(9))==S::progressed,"before lifetime");
        check(t.step(obs(10))==S::terminal&&t.end()==E::lifetime_expired&&f.writes==0,"lifetime");
    }
    {
        Fake f;f.close_ok=false;
        WebPreviewTransport t(f.port(),head,obs(0),{100,10});
        check(t.step(obs(0))==S::terminal&&t.end()==E::complete&&t.cleanup()==C::failed,"cleanup failure distinct");
        t.cancel(scope);check(f.closes==1,"cleanup no implicit retry");
    }
    {
        Fake f;{WebPreviewTransport t(f.port(),get,obs(0),{100,10});
            check(t.cleanup()==C::pending,"ownership pending");}
        check(f.closes==1&&f.disposition==WebClose::aborted,"destructor cleanup");
    }
    {
        Fake f;WebPreviewTransport t(f.port(),get,obs(0,A::denied),{100,10});
        check(t.end()==E::cancelled&&f.closes==1&&f.headers==0,"initial denied");
    }
    {
        Fake f;WebPreviewTransport t(f.port(),get,obs(0),{0,10});
        check(t.end()==E::faulted&&f.closes==1&&f.headers==0,"invalid budget");
    }
    {
        Fake f;auto port=f.port();port.body=nullptr;
        WebPreviewTransport t(port,get,obs(0),{100,10});
        check(t.end()==E::faulted&&t.cleanup()==C::unbound&&f.closes==0,"invalid binding no ownership");
    }
    std::printf("THERMION_WEB_TRANSPORT_CHECKS %u/%u\n",checks-failed,checks);
    return failed?1:0;
}
