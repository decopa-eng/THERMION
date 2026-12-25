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
    std::printf("THERMION_BAMBU_MAPPING_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
