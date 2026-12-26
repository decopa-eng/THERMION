#include "offline/printer_advisory_model.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=AdvisoryResult;using A=PrinterActivity;
constexpr AdvisoryConfig config(PrinterProvider p){return {{p,11,22},true,true,true,5,-10000,100000};}
void exercise(PrinterProvider provider){
    auto cfg=config(provider);PrinterAdvisoryModel m(cfg);
    PrinterSession s{cfg.source,1,1};
    PrinterPatch p{s,1,AdvisoryField<A>{0,A::idle},AdvisoryField<std::uint16_t>{0,0},
        AdvisoryField<std::int32_t>{0,0}};
    check(m.update(p,0)==R::refused&&!m.view(0).identity,"no session");
    auto wrong=s;wrong.source.firmware=23;
    check(m.begin(wrong,0)==R::refused,"wrong firmware");
    wrong=s;wrong.source.model=12;check(m.begin(wrong,0)==R::refused,"wrong model");
    wrong=s;wrong.source.provider=provider==PrinterProvider::bambu?PrinterProvider::prusa:PrinterProvider::bambu;
    check(m.begin(wrong,0)==R::refused,"wrong provider");
    check(m.begin(s,0)==R::accepted,"session");
    check(m.update(p,0)==R::accepted,"known zero fields");
    auto v=m.view(0);check(v.identity==s&&v.progress_permille&&v.progress_permille->value==0&&
        v.chamber_milli_c&&v.chamber_milli_c->value==0,"zero not unknown");
    check(m.update(p,0)==R::refused,"duplicate sequence");
    p={s,2,AdvisoryField<A>{2,A::printing},{},{}};
    check(m.update(p,2)==R::accepted,"partial update");
    v=m.view(5);check(v.activity&&v.activity->observed_at==2&&v.progress_permille&&
        v.progress_permille->observed_at==0,"omitted age unchanged exact boundary");
    v=m.view(6);check(v.activity&&!v.progress_permille&&!v.chamber_milli_c,"omitted expires");
    p={s,3,{},AdvisoryField<std::uint16_t>{6,{}},{}};
    check(m.update(p,6)==R::accepted,"explicit unknown");
    v=m.view(6);check(v.progress_permille&&!v.progress_permille->value,"unknown not zero");
    p={s,4,{},AdvisoryField<std::uint16_t>{6,0},{}};
    check(m.update(p,6)==R::accepted,"newer sequence same tick");
    v=m.view(6);check(v.progress_permille&&v.progress_permille->value==0,"known zero restored");
    p={s,5,AdvisoryField<A>{6,A::paused},AdvisoryField<std::uint16_t>{5,50},{}};
    check(m.update(p,6)==R::refused,"old field rejects patch atomically");
    v=m.view(6);check(v.activity&&v.activity->value==A::printing&&v.activity->observed_at==2,"no partial mutation");
    p={s,5,AdvisoryField<A>{7,A::paused},{},{}};
    check(m.update(p,6)==R::refused,"future field");
    p={s,5,AdvisoryField<A>{0,A::idle},{},{}};
    check(m.update(p,6)==R::refused,"expired field");
    p={s,5,AdvisoryField<A>{6,static_cast<A>(255)},{},{}};
    check(m.update(p,6)==R::refused,"invalid activity");
    p={s,5,{},AdvisoryField<std::uint16_t>{6,1001},{}};
    check(m.update(p,6)==R::refused,"invalid progress");
    p={s,5,{},{},AdvisoryField<std::int32_t>{6,100001}};
    check(m.update(p,6)==R::refused,"invalid fixture range");
    p={s,5,{},{},AdvisoryField<std::int32_t>{6,-10000}};
    check(m.update(p,6)==R::accepted,"corrected message not consumed by rejection");
    v=m.view(6);check(v.chamber_milli_c&&v.chamber_milli_c->value==-10000,"signed unit");
    check(m.begin(s,6)==R::refused,"session not reused");
    PrinterSession next{cfg.source,2,2};
    check(m.begin(next,7)==R::accepted,"new link session");
    v=m.view(7);check(v.identity==next&&!v.activity&&!v.progress_permille&&!v.chamber_milli_c,"no inherited data");
    p={s,6,AdvisoryField<A>{7,A::printing},{},{}};
    check(m.update(p,7)==R::refused,"old session callback");
    check(m.end(s,7)==R::refused&&m.view(7).identity==next,"old end no mutation");
    p={next,1,AdvisoryField<A>{6,A::printing},{},{}};
    check(m.update(p,7)==R::refused,"pre-session sample");
    p.activity=AdvisoryField<A>{7,A::fault};
    check(m.update(p,7)==R::accepted,"new observation advisory");
    check(m.end(next,7)==R::retired&&!m.view(7).identity,"end clears observations");
    check(m.begin(next,7)==R::refused,"retired identity");
    next.session=3;next.link=1;check(m.begin(next,7)==R::refused,"old link");
    next.link=2;check(m.begin(next,7)==R::accepted,"explicit new session same link");
    p={next,1,AdvisoryField<A>{7,A::idle},{},{}};
    check(m.update(p,7)==R::accepted,"new session sequence");
    check(!m.view(6).identity&&m.terminal(),"clock regression retires");
    ++next.session;check(m.begin(next,8)==R::refused,"terminal no revival");
}
constexpr bool upper(){
    auto cfg=config(PrinterProvider::bambu);
    constexpr auto top=std::numeric_limits<AdvisoryTick>::max();
    PrinterAdvisoryModel m(cfg);PrinterSession s{cfg.source,top,top};
    PrinterPatch p{s,top,{},AdvisoryField<std::uint16_t>{top-5,1000},{}};
    return m.begin(s,top-5)==R::accepted&&m.update(p,top)==R::accepted&&
        m.view(top).progress_permille->value==1000&&m.update(p,top)==R::refused;
}
static_assert(upper());
static_assert(!std::is_copy_constructible_v<PrinterAdvisoryModel>);
}
int main(){
    for(auto p:{PrinterProvider::bambu,PrinterProvider::klipper,PrinterProvider::snapmaker,PrinterProvider::prusa})exercise(p);
    auto cfg=config(PrinterProvider::bambu);cfg.chamber_supported=false;
    PrinterAdvisoryModel m(cfg);PrinterSession s{cfg.source,1,1};
    check(m.begin(s,0)==R::accepted,"limited fixture");
    PrinterPatch p{s,1,AdvisoryField<A>{0,A::idle},{},AdvisoryField<std::int32_t>{0,{}}};
    check(m.update(p,0)==R::refused&&!m.view(0).activity,"unsupported unknown still rejected");
    p.chamber_milli_c.reset();check(m.update(p,0)==R::accepted,"supported only");
    check(!m.view({}).identity&&m.terminal(),"missing time terminal");
    cfg.maximum_age=0;PrinterAdvisoryModel invalid(cfg);check(invalid.terminal(),"zero age config");
    cfg=config(PrinterProvider::bambu);cfg.source.model=0;PrinterAdvisoryModel bad_source(cfg);
    check(bad_source.terminal(),"missing source");
    cfg=config(PrinterProvider::bambu);cfg.minimum_chamber_milli_c=100001;PrinterAdvisoryModel bad_range(cfg);
    check(bad_range.terminal(),"inverted range");
    check(upper(),"upper identity and time boundary");
    std::printf("THERMION_OFFLINE_PRINTER_ADVISORY %u/%u\n",n-failed,n);
    return failed?1:0;
}
