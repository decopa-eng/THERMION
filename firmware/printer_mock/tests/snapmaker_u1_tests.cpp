#include "snapmaker_u1.hpp"
#include <cstdio>
#include <limits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,51,52,53,54};
constexpr Context context{session,Evidence::verified,Evidence::verified,{true,true},5,8};
constexpr U1Qualification qualification{session,SnapmakerFamily::u1,SnapmakerDialect::moonraker_query,
    Evidence::verified,Evidence::verified,21};
constexpr auto observed=U1Result::observed;
constexpr auto retired=U1Result::retired;
U1Query query(std::uint64_t id=1,std::uint64_t tick=10){
    return {session,id,Evidence::verified,Evidence::verified,Evidence::verified,
        {Sample<std::string_view>{id,tick,InputKind::value,"printing"},
         Sample<double>{id,tick,InputKind::value,0.0},21}};
}
}
int main(){
    U1Observer o;check(o.begin(context,qualification,10),"qualified U1");
    auto v=o.observe(10);
    check(v.job.state==FieldState::missing&&v.chamber_millicelsius.state==FieldState::missing,"no default observation");
    check(o.apply(query(),10)==observed,"first complete query");
    v=o.observe(10);
    check(v.job.value==Job::printing&&v.chamber_millicelsius.value==0,"zero preserved");
    auto q=query(3,12);q.fields.print_stats_state->value="cancelled";
    q.fields.temperature_celsius->observed_at=11;
    check(o.apply(q,12)==observed,"distinct request gaps allowed for full queries");
    v=o.observe(17);
    check(v.job.state==FieldState::stale&&v.chamber_millicelsius.state==FieldState::value&&
          v.chamber_millicelsius.observed_at==11,"independent expiry");
    check(o.observe(19).chamber_millicelsius.state==FieldState::stale,"temperature expires in silence");
    q=query(4,19);q.fields.temperature_celsius.reset();
    check(o.apply(q,19)==retired&&!o.observe(19).session,"missing requested field retires");
    check(!o.begin(context,qualification,19),"same generation cannot reopen");
    auto c=context;c.session.generation=2;auto qual=qualification;qual.session=c.session;
    check(o.begin(c,qual,19),"new U1 session");
    check(o.apply(query(99,1),1)==U1Result::ignored,"old epoch cannot regress clock");
    check(o.apply(query(99,99),99)==U1Result::ignored,"old epoch cannot advance clock");
    v=o.observe(19);check(v.session==c.session&&v.job.state==FieldState::missing,"new epoch intact");
    q=query(1,19);q.session=c.session;
    check(o.apply(q,19)==observed,"new session query");
    check(o.apply(q,19)==retired,"duplicate current query retires");
    for(unsigned raw=0;raw<256;++raw){
        U1Observer a;auto p=qualification;p.family=static_cast<SnapmakerFamily>(raw);
        check(a.begin(context,p,10)==(p.family==SnapmakerFamily::u1),"closed model family");
        U1Observer b;p=qualification;p.dialect=static_cast<SnapmakerDialect>(raw);
        check(b.begin(context,p,10)==(p.dialect==SnapmakerDialect::moonraker_query),"closed dialect");
        U1Observer d;p=qualification;p.qualified=static_cast<Evidence>(raw);
        check(d.begin(context,p,10)==(p.qualified==Evidence::verified),"closed qualification evidence");
        U1Observer e;p=qualification;p.object_inventory=static_cast<Evidence>(raw);
        check(e.begin(context,p,10)==(p.object_inventory==Evidence::verified),"closed inventory evidence");
    }
    for(unsigned mask=0;mask<4;++mask){
        U1Observer a;auto cfg=context;auto p=qualification;
        cfg.supported={bool(mask&1U),bool(mask&2U)};p.selected_sensor=(mask&2U)?21U:0U;
        check(a.begin(cfg,p,10),"capability subset");
        auto r=query();
        if(!(mask&1U))r.fields.print_stats_state.reset();
        if(!(mask&2U))r.fields.temperature_celsius.reset();
        check(a.apply(r,10)==observed,"complete requested subset");
        auto w=a.observe(10);
        check(w.job.state==((mask&1U)?FieldState::value:FieldState::unsupported),"job coverage");
        check(w.chamber_millicelsius.state==((mask&2U)?FieldState::value:FieldState::unsupported),"temperature coverage");
    }
    for(unsigned mode=0;mode<13;++mode){
        U1Observer a;check(a.begin(context,qualification,10),"mutation begin");
        check(a.apply(query(),10)==observed,"mutation baseline");
        auto r=query(2,11);
        switch(mode){
            case 0:r.request_id=0;break;
            case 1:r.request_id=1;break;
            case 2:r.correlated=Evidence::rejected;break;
            case 3:r.ready=Evidence::unknown;break;
            case 4:r.complete_query=Evidence::unknown;break;
            case 5:r.fields.print_stats_state.reset();break;
            case 6:r.fields.temperature_celsius.reset();break;
            case 7:r.fields.temperature_sensor=22;break;
            case 8:r.fields.print_stats_state->sequence=1;break;
            case 9:r.fields.temperature_celsius->sequence=1;break;
            case 10:r.fields.print_stats_state->observed_at=9;break;
            case 11:r.fields.temperature_celsius->observed_at=12;break;
            case 12:r.fields.temperature_sensor=0;break;
        }
        check(a.apply(r,11)==retired&&!a.observe(11).session,"ambiguous current query clears baseline");
    }
    U1Observer n;check(n.begin(context,qualification,10),"nonvalues begin");
    q=query();q.fields.print_stats_state->kind=InputKind::null_value;q.fields.print_stats_state->value.reset();
    q.fields.temperature_celsius->value=std::numeric_limits<double>::quiet_NaN();
    check(n.apply(q,10)==observed,"explicit null and invalid retained");
    v=n.observe(10);check(v.job.state==FieldState::null_value&&v.chamber_millicelsius.state==FieldState::invalid,"no value substitution");
    check(n.apply(query(2,9),9)==retired&&!n.observe(10).session,"current clock regression");
    U1Observer invalid;qual=qualification;qual.session.firmware=55;
    check(!invalid.begin(context,qual,10),"qualification exact identity");
    qual=qualification;qual.selected_sensor=0;check(!invalid.begin(context,qual,10),"required sensor identity");
    // Repeated begin is not a session replacement, but still checks time.
    {
        U1Observer a;
        check(a.begin(context,qualification,10),"repeat begin baseline");
        check(a.apply(query(),10)==observed,"repeat begin observations");
        auto next=context;next.session.generation=2;
        auto nextq=qualification;nextq.session=next.session;
        check(!a.begin(next,nextq,12),"active begin rejects replacement");
        auto const w=a.observe(12);
        check(w.session==session&&w.job.value==Job::printing&&
              w.job.observed_at==10&&w.chamber_millicelsius.observed_at==10,
              "active begin preserves slots");
        check(a.apply(query(2,11),11)==retired,"active begin advances clock");
        check(!a.begin(next,nextq,11),"retirement preserves clock floor");
        check(a.begin(next,nextq,12),"new generation at floor");
    }
    {
        U1Observer a;
        check(a.begin(context,qualification,10),"regressing begin baseline");
        check(a.apply(query(),10)==observed,"regressing begin observations");
        check(!a.begin(context,qualification,9)&&!a.observe(10).session,
              "regressing begin retires");
        check(!a.begin(context,qualification,10),"retired generation cannot reopen");
        auto next=context;next.session.generation=2;
        auto nextq=qualification;nextq.session=next.session;
        check(a.begin(next,nextq,10),"fresh generation after regression");
    }
    std::printf("THERMION_SNAPMAKER_U1_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
