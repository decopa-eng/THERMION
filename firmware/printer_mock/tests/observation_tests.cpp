#include "printer_observation.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,11,12,13,14};
constexpr Context context{session,Evidence::verified,Evidence::verified,{true,true},5,8};
constexpr auto value=FieldState::value;
constexpr auto stale=FieldState::stale;
Patch both(std::uint64_t seq,std::uint64_t tick){
    return {Sample<Job>{seq,tick,InputKind::value,Job::off},
        Sample<std::int32_t>{seq,tick,InputKind::value,0}};
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<Observer>);
    Observer o;
    check(!o.observe(0).session,"unavailable");
    check(o.begin(context,0),"verified synthetic session");
    auto v=o.observe(0);
    check(v.job.state==FieldState::missing&&v.chamber_millicelsius.state==FieldState::missing,"missing fields");
    auto a=o.apply(session,both(1,1),1);
    check(a.job==FieldResult::accepted&&a.chamber_temperature==FieldResult::accepted,"both accepted");
    v=o.observe(1);
    check(v.job.state==value&&v.job.value==Job::off&&v.chamber_millicelsius.state==value&&v.chamber_millicelsius.value==0,"explicit off and zero");
    auto patch=both(2,4);patch.chamber_millicelsius.reset();patch.job->value=Job::printing;
    a=o.apply(session,patch,4);
    check(a.job==FieldResult::accepted&&a.chamber_temperature==FieldResult::omitted,"partial patch");
    v=o.observe(8);
    check(v.job.value==Job::printing&&v.job.observed_at==4&&v.chamber_millicelsius.value==0&&v.chamber_millicelsius.observed_at==1,"independent freshness");
    v=o.observe(9);
    check(v.job.state==stale&&!v.job.value&&v.chamber_millicelsius.state==stale&&!v.chamber_millicelsius.value,"exclusive expiry");
    a=o.apply(session,both(1,9),9);
    check(a.job==FieldResult::ignored&&a.chamber_temperature==FieldResult::ignored,"duplicate cannot refresh");
    a=o.apply(session,both(3,0),9);
    check(a.job==FieldResult::ignored&&a.chamber_temperature==FieldResult::ignored,"older time cannot refresh");
    a=o.apply(session,both(3,10),9);
    check(a.job==FieldResult::ignored&&a.chamber_temperature==FieldResult::ignored,"future cannot refresh");
    patch=both(3,9);patch.job->kind=InputKind::null_value;patch.job->value.reset();
    patch.chamber_millicelsius->kind=InputKind::invalid;patch.chamber_millicelsius->value.reset();
    a=o.apply(session,patch,9);v=o.observe(9);
    check(a.job==FieldResult::accepted&&a.chamber_temperature==FieldResult::invalid,"explicit null and invalid");
    check(v.job.state==FieldState::null_value&&v.chamber_millicelsius.state==FieldState::invalid,"distinct nonvalues");
    patch=both(4,10);patch.job->value=static_cast<Job>(255);patch.chamber_millicelsius->value.reset();
    a=o.apply(session,patch,10);v=o.observe(10);
    check(a.job==FieldResult::invalid&&a.chamber_temperature==FieldResult::invalid&&
          v.job.state==FieldState::invalid&&v.chamber_millicelsius.state==FieldState::invalid,"malformed invalidates current field");
    o.retire();check(!o.observe(10).session,"retired");
    check(!o.begin(context,10),"same generation replay");
    auto c=context;c.session.generation=2;
    check(o.begin(c,10),"new session");
    a=o.apply(session,both(99,10),10);v=o.observe(10);
    check(a.job==FieldResult::ignored&&v.job.state==FieldState::missing&&!v.job.value,"old session isolated");
    a=o.apply(c.session,both(1,9),10);v=o.observe(10);
    check(a.job==FieldResult::ignored&&a.chamber_temperature==FieldResult::ignored,"pre-session sample rejected");
    check(v.job.state==FieldState::missing&&v.chamber_millicelsius.state==FieldState::missing,"pre-session cannot populate fields");
    a=o.apply(c.session,both(1,10),10);
    check(a.job==FieldResult::accepted&&a.chamber_temperature==FieldResult::accepted,"session boundary inclusive");
    check(!o.observe(9).session,"clock regression retires");
    check(!o.begin(c,10),"retired generation not reused");
    for(unsigned mask=0;mask<4;++mask){
        Observer x;auto cfg=context;cfg.supported={bool(mask&1U),bool(mask&2U)};
        check(x.begin(cfg,0),"capability start");
        auto r=x.apply(session,both(1,0),0);auto w=x.observe(0);
        check(r.job==((mask&1U)?FieldResult::accepted:FieldResult::ignored),"job capability");
        check(r.chamber_temperature==((mask&2U)?FieldResult::accepted:FieldResult::ignored),"temperature capability");
        check(w.job.state==((mask&1U)?value:FieldState::unsupported),"job view");
        check(w.chamber_millicelsius.state==((mask&2U)?value:FieldState::unsupported),"temperature view");
    }
    for(unsigned raw=0;raw<256;++raw){
        Observer x;check(x.begin(context,0),"enum start");
        auto p=both(1,0);p.job->value=static_cast<Job>(raw);
        auto r=x.apply(session,p,0);auto w=x.observe(0);
        check((r.job==FieldResult::accepted)==(raw<=7),"closed job enum");
        check((w.job.state==value)==(raw<=7),"closed job view");
        Observer y;check(y.begin(context,0),"kind start");
        p=both(1,0);p.job->kind=static_cast<InputKind>(raw);
        r=y.apply(session,p,0);w=y.observe(0);
        check((r.job==FieldResult::accepted)==(raw==0),"closed kind enum with value");
        check((w.job.state==value)==(raw==0),"closed kind view");
        Observer z;auto cfg=context;cfg.identity=static_cast<Evidence>(raw);
        check(z.begin(cfg,0)==(raw==1),"identity evidence");
        Observer q;cfg=context;cfg.capabilities=static_cast<Evidence>(raw);
        check(q.begin(cfg,0)==(raw==1),"capability evidence");
    }
    for(unsigned mode=0;mode<7;++mode){
        Observer x;auto cfg=context;
        switch(mode){
            case 0:cfg.session.generation=0;break;
            case 1:cfg.session.provider=0;break;
            case 2:cfg.session.peer=0;break;
            case 3:cfg.session.model=0;break;
            case 4:cfg.session.firmware=0;break;
            case 5:cfg.job_max_age=0;break;
            case 6:cfg.temperature_max_age=0;break;
        }
        check(!x.begin(cfg,0),"invalid scope");
    }
    auto const max=std::numeric_limits<std::uint64_t>::max();
    Observer x;check(x.begin(context,max-8),"large clock start");
    a=x.apply(session,both(max,max-8),max-8);check(a.job==FieldResult::accepted,"maximum sequence");
    v=x.observe(max);check(v.job.state==stale&&v.chamber_millicelsius.state==stale,"no age wrap");
    a=x.apply(session,both(1,max),max);check(a.job==FieldResult::ignored,"no sequence wrap");
    std::printf("THERMION_PRINTER_OBSERVATION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
