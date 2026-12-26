#include "bambu_mapping.hpp"
#include <array>
#include <cstdio>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,41,42,43,44};
constexpr Context context{session,Evidence::verified,Evidence::verified,{true,true},5,8};
BambuReport report(std::uint64_t n,std::uint64_t t,ReportKind kind=ReportKind::full){
    return {session,n,kind,Evidence::verified,
        Sample<std::string_view>{n,t,InputKind::value,"RUNNING"},
        Sample<std::int32_t>{n,t,InputKind::value,0}};
}
constexpr auto observed=BambuResult::observed;
constexpr auto retired=BambuResult::retired;
}
int main(){
    BambuObserver o;check(o.begin(context,10),"begin");
    check(o.apply(report(1,10),10)==observed,"full baseline");
    auto v=o.observe(10);
    check(v.job.value==Job::printing&&v.chamber_millicelsius.value==0,"explicit values");
    auto r=report(2,12,ReportKind::delta);
    r.legacy_job->value="PAUSE";r.chamber_millicelsius.reset();
    check(o.apply(r,12)==observed,"partial delta");
    v=o.observe(14);
    check(v.job.value==Job::paused&&v.job.observed_at==12&&v.chamber_millicelsius.observed_at==10,"no delta refresh");
    v=o.observe(18);
    check(v.job.state==FieldState::stale&&v.chamber_millicelsius.state==FieldState::stale,"age expiry");
    check(o.apply(report(4,18),18)==retired,"gap retires");
    check(!o.observe(18).session,"gap clears");
    check(!o.begin(context,18),"same generation forbidden");
    auto c=context;c.session.generation=2;
    check(o.begin(c,18),"new session");
    check(o.apply(report(1,18),18)==BambuResult::ignored,"old session");
    check(o.apply(report(1,17),17)==BambuResult::ignored,"old session cannot regress clock");
    check(o.apply(report(1,99),99)==BambuResult::ignored,"old session cannot advance clock");
    check(o.observe(18).session==c.session,"current session survives unrelated ticks");
    r=report(1,18,ReportKind::delta);r.session=c.session;
    check(o.apply(r,18)==retired,"new session needs full");
    for(unsigned mask=0;mask<4;++mask){
        BambuObserver x;auto cfg=context;cfg.supported={bool(mask&1U),bool(mask&2U)};
        check(x.begin(cfg,10),"capability start");
        auto p=report(1,10);if(!(mask&1U))p.legacy_job.reset();if(!(mask&2U))p.chamber_millicelsius.reset();
        check(x.apply(p,10)==observed,"full supported coverage");
        auto w=x.observe(10);
        check(w.job.state==((mask&1U)?FieldState::value:FieldState::unsupported),"job capability");
        check(w.chamber_millicelsius.state==((mask&2U)?FieldState::value:FieldState::unsupported),"temperature capability");
    }
    for(unsigned mode=0;mode<11;++mode){
        BambuObserver x;check(x.begin(context,10),"mutation begin");
        auto p=report(1,10);
        switch(mode){
            case 0:p.kind=ReportKind::delta;break;
            case 1:p.kind=static_cast<ReportKind>(255);break;
            case 2:p.continuity=Evidence::unknown;break;
            case 3:p.ordinal=0;break;
            case 4:p.ordinal=2;break;
            case 5:p.legacy_job.reset();break;
            case 6:p.chamber_millicelsius.reset();break;
            case 7:p.legacy_job->sequence=2;break;
            case 8:p.chamber_millicelsius->sequence=2;break;
            case 9:p.legacy_job->observed_at=9;break;
            case 10:p.chamber_millicelsius->observed_at=11;break;
        }
        check(x.apply(p,10)==retired&&!x.observe(10).session,"ambiguous baseline retired");
    }
    constexpr std::array names{std::string_view{"RUNNING"},std::string_view{"PAUSE"},
        std::string_view{"FINISH"},std::string_view{"FAILED"}};
    constexpr std::array states{Job::printing,Job::paused,Job::complete,Job::fault};
    for(std::size_t n=0;n<names.size();++n){
        BambuObserver x;check(x.begin(context,10),"mapping begin");
        auto p=report(1,10);p.legacy_job->value=names[n];
        check(x.apply(p,10)==observed&&x.observe(10).job.value==states[n],"exact state");
    }
    for(auto name:{"IDLE","SLICING","PREPARE","FINISHING","running","","OFF"}){
        BambuObserver x;check(x.begin(context,10),"unknown begin");
        auto p=report(1,10);p.legacy_job->value=name;
        check(x.apply(p,10)==observed&&x.observe(10).job.state==FieldState::invalid,"unknown not inferred");
    }
    for(unsigned mode=0;mode<4;++mode){
        BambuObserver x;check(x.begin(context,10),"subsequent begin");
        check(x.apply(report(1,10),10)==observed,"subsequent baseline");
        auto p=report(2,11,ReportKind::delta);
        if(mode==0)p.ordinal=1;
        if(mode==1)p.continuity=Evidence::rejected;
        if(mode==2)p.legacy_job->observed_at=9;
        if(mode==3){p.kind=ReportKind::full;p.chamber_millicelsius.reset();}
        check(x.apply(p,11)==retired&&!x.observe(11).session,"subsequent ambiguity");
    }
    BambuObserver x;check(x.begin(context,10),"null begin");
    r=report(1,10);r.legacy_job->kind=InputKind::null_value;r.legacy_job->value.reset();
    r.chamber_millicelsius->kind=InputKind::invalid;r.chamber_millicelsius->value.reset();
    check(x.apply(r,10)==observed,"explicit nonvalues");
    v=x.observe(10);check(v.job.state==FieldState::null_value&&v.chamber_millicelsius.state==FieldState::invalid,"nonvalues distinct");
    check(!x.observe(9).session,"clock regression");
    // Test all 16-bit current words with independently varied target words.
    for(unsigned current=0;current<=65535;++current){
        BambuObserver y;check(y.begin(context,10,PackedUnits::whole_celsius),"packed begin");
        auto p=report(1,10);p.chamber_millicelsius.reset();
        auto const target=65535U-current;
        p.packed_chamber=Sample<std::uint32_t>{1,10,InputKind::value,
            static_cast<std::uint32_t>((target<<16U)|current)};
        check(y.apply(p,10)==observed,"packed full");
        auto const w=y.observe(10);
        check(w.chamber_millicelsius.state==FieldState::value&&
              w.chamber_millicelsius.value==static_cast<std::int32_t>(current)*1000,
              "only current word published");
    }
    for(unsigned raw=0;raw<256;++raw){
        BambuObserver y;
        check(y.begin(context,10,static_cast<PackedUnits>(raw))==(raw<=1),"closed unit enum");
    }
    for(unsigned mask=0;mask<8;++mask){
        BambuObserver y;
        auto const units=(mask&1U)?PackedUnits::whole_celsius:PackedUnits::unknown;
        check(y.begin(context,10,units),"dual begin");
        auto p=report(1,10);
        p.chamber_millicelsius->value=(mask&2U)?25000:24000;
        p.packed_chamber=Sample<std::uint32_t>{1,10,InputKind::value,24U|(999U<<16U)};
        if(mask&4U)p.chamber_millicelsius.reset();
        check(y.apply(p,10)==observed,"dual report");
        auto const w=y.observe(10);
        bool const valid=(mask&1U)&&(!(mask&2U)||(mask&4U));
        check((w.chamber_millicelsius.state==FieldState::value)==valid,"qualification and conflict");
        check(valid?w.chamber_millicelsius.value==24000:!w.chamber_millicelsius.value,"no fallback");
    }
    for(unsigned mode=0;mode<4;++mode){
        BambuObserver y;check(y.begin(context,10,PackedUnits::whole_celsius),"ambiguous begin");
        check(y.apply(report(1,10),10)==observed,"legacy baseline");
        auto p=report(2,11,ReportKind::delta);
        p.packed_chamber=Sample<std::uint32_t>{2,11,InputKind::value,1U};
        if(mode==0)p.packed_chamber->sequence=1;
        if(mode==1)p.packed_chamber->observed_at=10;
        if(mode==2){p.chamber_millicelsius.reset();p.packed_chamber->observed_at=12;}
        if(mode==3){p.chamber_millicelsius.reset();p.packed_chamber->observed_at=9;}
        check(y.apply(p,11)==retired&&!y.observe(11).session,"ambiguous packed timing");
    }
    BambuObserver dual;check(dual.begin(context,10,PackedUnits::whole_celsius),"dual lifecycle");
    auto p=report(1,10);
    check(dual.apply(p,10)==observed,"legacy baseline");
    p=report(2,11,ReportKind::delta);
    p.packed_chamber=Sample<std::uint32_t>{2,11,InputKind::value,2U};
    check(dual.apply(p,11)==observed,"conflict recorded");
    v=dual.observe(11);
    check(v.chamber_millicelsius.state==FieldState::invalid&&!v.chamber_millicelsius.value,"conflict clears old value");
    p=report(3,12,ReportKind::delta);p.chamber_millicelsius.reset();
    p.packed_chamber=Sample<std::uint32_t>{3,12,InputKind::null_value,{}};
    check(dual.apply(p,12)==observed&&dual.observe(12).chamber_millicelsius.state==FieldState::null_value,"qualified explicit null");
    dual.retire();auto newer=context;newer.session.generation=2;
    check(dual.begin(newer,12),"new session without units");
    p=report(1,12);p.session=newer.session;p.chamber_millicelsius.reset();
    p.packed_chamber=Sample<std::uint32_t>{1,12,InputKind::value,1U};
    check(dual.apply(p,12)==observed&&dual.observe(12).chamber_millicelsius.state==FieldState::invalid,"units not inherited");
    // Empty preflight/delta must neither refresh observations nor bypass
    // the monotonic clock, including when neither field is supported.
    for(unsigned mask=0;mask<4;++mask){
        BambuObserver y;auto cfg=context;cfg.supported={bool(mask&1U),bool(mask&2U)};
        check(y.begin(cfg,10),"preflight begin");
        auto first=report(1,10);
        if(!(mask&1U))first.legacy_job.reset();
        if(!(mask&2U))first.chamber_millicelsius.reset();
        check(y.apply(first,10)==observed,"preflight baseline");
        auto empty=report(2,12,ReportKind::delta);
        empty.legacy_job.reset();empty.chamber_millicelsius.reset();
        check(y.apply(empty,12)==observed,"empty delta accepted");
        auto const w=y.observe(12);
        check(w.session==cfg.session&&
              ((mask&1U)?w.job.observed_at==10:w.job.state==FieldState::unsupported)&&
              ((mask&2U)?w.chamber_millicelsius.observed_at==10:w.chamber_millicelsius.state==FieldState::unsupported),
              "empty delta preserves observations");
        empty.ordinal=3;
        check(y.apply(empty,11)==retired&&!y.observe(12).session,"empty delta clock regression retires");
    }
    {
        BambuObserver y;check(y.begin(context,10),"malformed clock begin");
        check(y.apply(report(1,10),10)==observed,"malformed clock baseline");
        auto bad=report(3,20,ReportKind::delta);
        check(y.apply(bad,20)==retired,"gap advances clock before retirement");
        auto next=context;next.session.generation=2;
        check(!y.begin(next,19),"retirement preserves monotonic clock");
        check(y.begin(next,20),"fresh generation at valid tick");
    }
    std::printf("THERMION_BAMBU_MAPPING_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
