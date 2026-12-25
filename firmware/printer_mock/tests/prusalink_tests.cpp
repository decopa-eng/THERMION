#include "prusalink_mapping.hpp"
#include <array>
#include <cstdio>
#include <limits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,31,32,33,34};
constexpr Context context{session,Evidence::verified,Evidence::verified,{true,false},5,0};
PrusaJobResponse job(std::string_view state,std::uint64_t seq=1,std::uint64_t tick=10){
    return {200,true,PrusaJobFields{420,InputKind::value,state},seq,tick};
}
void empty(PrusaObservation const& v){
    check(!v.job_id&&!v.patch.job&&!v.patch.chamber_millicelsius,"no ambiguous observation");
}
}
int main(){
    constexpr std::array states{std::string_view{"PRINTING"},std::string_view{"PAUSED"},
        std::string_view{"FINISHED"},std::string_view{"STOPPED"},std::string_view{"ERROR"}};
    constexpr std::array values{Job::printing,Job::paused,Job::complete,Job::stopped,Job::fault};
    for(std::size_t n=0;n<states.size();++n){
        auto const r=map_prusalink(job(states[n]));
        check(r.result==PrusaResult::job_observed&&r.job_id==420,"known job identity");
        check(r.patch.job&&r.patch.job->value==values[n]&&r.patch.job->sequence==1&&
              r.patch.job->observed_at==10&&r.patch.job->kind==InputKind::value,"known job mapping");
        check(!r.patch.chamber_millicelsius,"no chamber inference");
    }
    for(auto state:{"IDLE","BUSY","ATTENTION","READY","CANCELLED","printing","OFF","","FINISHED "}){
        auto const r=map_prusalink(job(state));
        check(r.result==PrusaResult::malformed,"not a documented job state");empty(r);
    }
    for(unsigned status=0;status<=65535;++status){
        if(status==200||status==204)continue;
        auto in=job("PRINTING");in.status=static_cast<std::uint16_t>(status);
        auto const r=map_prusalink(in);
        check(r.result==PrusaResult::unavailable&&!r.job_id&&!r.patch.job&&!r.patch.chamber_millicelsius,
              "closed HTTP status inventory");
    }
    for(unsigned kind=0;kind<256;++kind){
        auto in=job("PRINTING");in.job->state_kind=static_cast<InputKind>(kind);
        auto const r=map_prusalink(in);
        check((r.result==PrusaResult::job_observed)==(kind==0),"closed input kind");
        if(kind!=0)empty(r);
    }
    for(unsigned mode=0;mode<5;++mode){
        auto in=job("PRINTING");
        switch(mode){
            case 0:in.body_present=false;break;
            case 1:in.job.reset();break;
            case 2:in.job->id.reset();break;
            case 3:in.job->state.reset();break;
            case 4:in.sequence=0;break;
        }
        auto const r=map_prusalink(in);
        check(r.result==PrusaResult::malformed,"missing required evidence");empty(r);
    }
    PrusaJobResponse no_job{204,false,{},2,11};
    auto r=map_prusalink(no_job);
    check(r.result==PrusaResult::no_current_job&&!r.job_id&&r.patch.job&&
          r.patch.job->kind==InputKind::null_value&&!r.patch.job->value&&
          r.patch.job->sequence==2&&r.patch.job->observed_at==11&&!r.patch.chamber_millicelsius,
          "explicit no current job");
    for(unsigned mode=0;mode<3;++mode){
        auto in=no_job;
        if(mode==0)in.body_present=true;
        if(mode==1)in.job=job("PRINTING").job;
        if(mode==2)in.sequence=0;
        r=map_prusalink(in);check(r.result==PrusaResult::malformed,"ambiguous 204");empty(r);
    }
    for(auto id:{std::int64_t{0},std::int64_t{-1},std::numeric_limits<std::int64_t>::min(),
                 std::numeric_limits<std::int64_t>::max()}){
        auto in=job("PRINTING");in.job->id=id;r=map_prusalink(in);
        check(r.result==PrusaResult::job_observed&&r.job_id==id,"opaque signed job identity");
    }
    Observer observer;check(observer.begin(context,10),"observer start");
    auto apply=observer.apply(session,map_prusalink(job("PRINTING")).patch,10);
    check(apply.job==FieldResult::accepted,"printing accepted");
    auto v=observer.observe(10);
    check(v.job.value==Job::printing&&v.chamber_millicelsius.state==FieldState::unsupported,"no chamber capability");
    apply=observer.apply(session,map_prusalink(no_job).patch,11);
    v=observer.observe(11);
    check(apply.job==FieldResult::accepted&&v.job.state==FieldState::null_value&&!v.job.value,"no job clears old value");
    apply=observer.apply(session,map_prusalink(job("FINISHED",1,10)).patch,11);
    check(apply.job==FieldResult::ignored,"old job cannot revive");
    apply=observer.apply(session,map_prusalink(job("STOPPED",3,12)).patch,12);
    v=observer.observe(12);
    check(apply.job==FieldResult::accepted&&v.job.value==Job::stopped,"stop distinct");
    auto bad=job("IDLE",4,13);r=map_prusalink(bad);
    check(r.result==PrusaResult::malformed,"invalid job envelope");
    // Explicit caller retirement is required; not claimed as an integrated owner.
    observer.retire();
    check(!observer.observe(13).session,"invalid envelope retired by caller");
    std::printf("THERMION_PRUSALINK_MAPPING_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
