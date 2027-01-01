#include "web_provider.hpp"
#include "web_sdk_result.hpp"
#include <limits>
#include <cstdio>
#include <type_traits>
#include <string_view>
#include <string>
using namespace thm;
static_assert(!std::is_copy_constructible_v<WebPreviewProvider>);
static_assert(!std::is_move_constructible_v<WebPreviewProvider>);
namespace {
constexpr WebTransferScope scope{21,34},foreign{21,35};
constexpr auto yes=WebAdmission::admitted;
WebTransferObservation obs(std::uint64_t now){return {scope,now,yes};}
struct Fake {
    unsigned checks{},sends{},releases{};
    unsigned deny_at{};
    bool valid{true},full{true};
    WebRawWrite result{WebRawOutcome::accepted,0};
    WebProviderRelease released{WebProviderRelease::confirmed};
    WebClose disposition{WebClose::aborted};
    std::size_t last_size{};
    bool saw_header{};
    std::string_view expected_header{};
    bool header_matches{true};
    static bool guard(void* ctx,WebTransferScope s) noexcept{
        auto& f=*static_cast<Fake*>(ctx);++f.checks;
        f.valid=f.valid&&s==scope;return f.checks!=f.deny_at;
    }
    static WebRawWrite send(void* ctx,WebTransferScope s,std::span<std::byte const> bytes) noexcept{
        auto& f=*static_cast<Fake*>(ctx);++f.sends;
        f.valid=f.valid&&s==scope&&!bytes.empty();f.last_size=bytes.size();
        if(!f.expected_header.empty()){
            auto const text=std::string_view(reinterpret_cast<char const*>(bytes.data()),bytes.size());
            f.header_matches=f.header_matches&&text==f.expected_header;
        }
        if(f.sends==1){
            auto const text=std::string_view(reinterpret_cast<char const*>(bytes.data()),bytes.size());
            f.saw_header=text.starts_with("HTTP/1.1 200 OK\r\n")&&text.ends_with("\r\n\r\n");
        }
        return f.full?WebRawWrite{WebRawOutcome::accepted,bytes.size()}:f.result;
    }
    static WebProviderRelease release(void* ctx,WebTransferScope s,WebClose d) noexcept{
        auto& f=*static_cast<Fake*>(ctx);++f.releases;f.valid=f.valid&&s==scope;f.disposition=d;
        return f.released;
    }
    WebRawProvider raw() noexcept{return {this,guard,send,release};}
};
}
int main(){
    unsigned checks=0,failed=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failed;std::printf("FAIL %s\n",label);}};
    auto const get=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"gzip"});
    auto const head=plan_web_preview({yes,WebMethod::head,WebRoute::preview,true,"gzip"});
    using I=WebIo;using O=WebRawOutcome;using R=WebProviderRelease;using E=WebLifecycleEnd;
    using S=WebStep;using C=WebCleanup;
    {
        Fake f;WebPreviewProvider p(f.raw(),scope);auto port=p.bind();
        check(port.context==&p&&port.headers&&port.body&&port.close,"bind");
        check(!p.bind().headers,"single binding");
        WebPreviewTransport t(port,get,obs(0),{100,20});
        check(t.step(obs(0))==S::progressed&&f.saw_header&&f.sends==1&&f.checks==2,"header exact guard");
        // Bound the complete transfer by the actual immutable representation,
        // not the chunk count of the historical smaller diagnostic asset.
        const auto chunks=(get.content_length()+511U)/512U;
        for(std::uint64_t tick=1;t.end()==E::none&&tick<=chunks;++tick){
            auto step=t.step(obs(tick));check(step==S::progressed||step==S::terminal,"bounded body");
            check(f.last_size<=512,"body cap");
        }
        check(t.end()==E::complete&&t.acknowledged()==get.content_length(),"completed exact body");
        check(f.releases==1&&f.disposition==WebClose::completed&&p.release_state()==R::confirmed&&t.cleanup()==C::released&&f.valid,"released");
        check(f.checks==2*f.sends&&f.sends==1U+chunks,"guard both sides and exact chunk count");
    }
    {
        Fake f;f.full=false;f.result={O::no_progress,0};WebPreviewProvider p(f.raw(),scope);
        WebPreviewTransport t(p.bind(),get,obs(0),{100,20});
        check(t.step(obs(1))==S::blocked&&f.sends==1,"proven header block");
        f.full=true;check(t.step(obs(2))==S::progressed&&f.sends==2,"header retry");
        f.full=false;f.result={O::accepted,1};
        check(t.step(obs(3))==S::progressed&&t.acknowledged()==1,"partial body allowed");
        f.result={O::no_progress,0};
        check(t.step(obs(4))==S::blocked&&t.acknowledged()==1,"body block");
        t.cancel(scope);check(f.releases==1&&f.disposition==WebClose::aborted,"cancel");
    }
    for(auto r:{WebRawWrite{O::accepted,1},WebRawWrite{O::accepted,0},WebRawWrite{O::accepted,999},
        WebRawWrite{O::no_progress,1},WebRawWrite{O::uncertain,0},
        WebRawWrite{O::uncertain,1},WebRawWrite{static_cast<O>(255),0}}){
        Fake f;f.full=false;f.result=r;WebPreviewProvider p(f.raw(),scope);
        WebPreviewTransport t(p.bind(),get,obs(0),{100,20});
        check(t.step(obs(1))==S::terminal&&t.end()==E::faulted,"header ambiguity abort");
        check(t.step(obs(2))==S::ignored&&f.sends==1&&f.releases==1,"no header retry");
        check(f.disposition==WebClose::aborted&&t.acknowledged()==0,"abort disposition");
    }
    for(unsigned deny:{1U,2U,3U,4U}){
        Fake f;f.deny_at=deny;WebPreviewProvider p(f.raw(),scope);
        WebPreviewTransport t(p.bind(),get,obs(0),{100,20});
        auto first=t.step(obs(1));
        if(deny>2){check(first==S::progressed,"initial header");auto second=t.step(obs(2));check(second==S::terminal,"body guard abort");}
        else check(first==S::terminal,"header guard abort");
        check(t.end()==E::faulted&&t.acknowledged()==0,"no invalid progress credited");
        check(f.sends==deny/2&&f.releases==1&&f.disposition==WebClose::aborted,"guard no retry");
    }
    for(auto r:{R::confirmed,R::deferred,R::failed,R::none,static_cast<R>(255)}){
        Fake f;f.released=r;WebPreviewProvider p(f.raw(),scope);
        WebPreviewTransport t(p.bind(),head,obs(0),{100,20});
        check(t.step(obs(1))==S::terminal&&t.end()==E::complete&&f.sends==1,"HEAD no body");
        check(t.cleanup()==(r==R::confirmed?C::released:C::failed),"only confirmed release");
        auto expected=r==R::confirmed||r==R::deferred?r:R::failed;
        check(p.release_state()==expected&&f.releases==1,"release classification");
        t.cancel(scope);check(f.releases==1,"no repeated release");
    }
    {
        Fake f;WebPreviewProvider p(f.raw(),scope);auto port=p.bind();
        check(port.headers(port.context,foreign,get)==I::failed&&f.sends==0,"foreign header");
        check(!port.close(port.context,foreign,WebClose::aborted)&&f.releases==0,"foreign close");
        WebPreviewTransport t(port,get,obs(0),{100,20});
        check(t.step(obs(1))==S::progressed,"owner retained");
    }
    {
        Fake f;auto raw=f.raw();raw.send=nullptr;WebPreviewProvider p(raw,scope);
        check(!p.bind().headers&&f.releases==0,"invalid provider no ownership");
    }
    // Independently construct every supported header, then exercise the actual
    // provider-local scratch and synchronous raw-send boundary. This is a
    // framing fixture, not evidence of real admission or socket ownership.
    struct HeaderCase{WebPreviewRequest request;unsigned code;char const* phrase;};
    using M=WebMethod;using Route=WebRoute;
    HeaderCase const headers[]={
        {{yes,M::get,Route::preview,true,"gzip"},200,"OK"},
        {{yes,M::head,Route::preview,true,"gzip"},200,"OK"},
        {{yes,M::get,Route::preview,true,"gzip;q=2"},400,"Bad Request"},
        {{WebAdmission::denied,M::get,Route::preview,true,"gzip"},403,"Forbidden"},
        {{yes,M::get,Route::missing,true,"gzip"},404,"Not Found"},
        {{yes,M::unsupported,Route::preview,true,"gzip"},405,"Method Not Allowed"},
        {{yes,M::get,Route::preview,true,"br"},406,"Not Acceptable"}
    };
    for(auto const& c:headers){
        auto const plan=plan_web_preview(c.request);
        check(plan.status()==c.code,"provider status fixture");
        std::string expected="HTTP/1.1 "+std::to_string(c.code)+" "+c.phrase+
            "\r\nContent-Length: "+std::to_string(c.code==200?web_asset_representation().body.size():0U)+"\r\n";
        if(c.code==200)expected+="Content-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\n";
        expected+="Cache-Control: no-store\r\n";
        if(c.code==200||c.code==406)expected+="Vary: Accept-Encoding\r\n";
        if(c.code==405)expected+="Allow: GET, HEAD\r\n";
        expected+="Connection: close\r\n\r\n";
        for(bool retry:{false,true}){
            Fake f;f.expected_header=expected;
            WebPreviewProvider p(f.raw(),scope);auto port=p.bind();
            if(retry){
                f.full=false;f.result={O::no_progress,0};
                check(port.headers(port.context,scope,plan)==I::blocked&&
                      f.sends==1&&f.checks==2&&f.header_matches,"exact blocked header");
                f.full=true;
            }
            check(port.headers(port.context,scope,plan)==I::committed,"exact header commit");
            check(f.header_matches&&f.last_size==expected.size(),"raw header bytes and length");
            auto const sends=retry?2U:1U;
            check(f.sends==sends&&f.checks==2*sends&&f.valid,"header guards and send count");
            check(port.headers(port.context,scope,plan)==I::failed&&
                  f.sends==sends&&f.checks==2*sends,"no duplicate committed header");
            check(port.close(port.context,scope,WebClose::aborted),"fixture close");
            check(p.release_state()==R::confirmed&&f.releases==1&&
                  !port.close(port.context,scope,WebClose::aborted)&&f.releases==1,"release exactly once");
        }
    }
    // Signed SDK result boundaries, including zero, timeout and impossible
    // positive over-reporting. No SDK operation is performed by this fixture.
    for(std::size_t requested:{std::size_t{0},std::size_t{1},std::size_t{191},
        std::size_t{192},std::size_t{511},std::size_t{512},std::size_t{513},
        std::numeric_limits<std::size_t>::max()}){
        for(int result:{std::numeric_limits<int>::min(),-3,-2,-1,0,1,2,191,192,511,512,513,
                       std::numeric_limits<int>::max()}){
            auto const mapped=classify_httpd_send(result,requested);
            bool const accepted=requested>0&&requested<=512&&result>0&&
                static_cast<std::size_t>(result)<=requested;
            check(mapped.outcome==(accepted?O::accepted:O::uncertain),"SDK send verdict");
            check(mapped.bytes==(accepted?static_cast<std::size_t>(result):0U),"SDK accepted count");
        }
    }
    for(int result:{std::numeric_limits<int>::min(),-3,-2,-1,0,1,256,std::numeric_limits<int>::max()}){
        check(classify_httpd_trigger_close(result)==(result==0?R::deferred:R::failed),"SDK close never confirmed");
    }
    for(int result:{-3,-2,-1,0,1,513}){
        Fake f;WebPreviewProvider p(f.raw(),scope);
        f.full=false;f.result=classify_httpd_send(result,web_wire_scratch_capacity);
        f.released=classify_httpd_trigger_close(0);
        WebPreviewTransport t(p.bind(),get,obs(0),{100,20});
        check(t.step(obs(1))==S::terminal&&t.end()==E::faulted,"SDK ambiguous or partial header abort");
        check(t.acknowledged()==0&&f.sends==1&&t.step(obs(2))==S::ignored,"SDK no header retry");
        check(t.cleanup()==C::failed&&p.release_state()==R::deferred&&f.releases==1,"SDK close deferred");
    }
    {
        Fake f;WebPreviewProvider p(f.raw(),scope);
        f.released=classify_httpd_trigger_close(0);
        WebPreviewTransport t(p.bind(),get,obs(0),{100,20});
        check(t.step(obs(1))==S::progressed,"SDK header committed fixture");
        f.full=false;f.result=classify_httpd_send(1,512);
        check(t.step(obs(2))==S::progressed&&t.acknowledged()==1,"SDK partial body");
        f.result=classify_httpd_send(0,512);
        check(t.step(obs(3))==S::terminal&&t.end()==E::faulted&&t.acknowledged()==1,"SDK zero body abort");
        check(t.step(obs(4))==S::ignored&&f.sends==3&&f.releases==1,"SDK no ambiguous body retry");
    }
    std::printf("THERMION_WEB_PROVIDER_CHECKS %u/%u\n",checks-failed,checks);
    return failed?1:0;
}
