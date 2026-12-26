#include "moonraker_mapping.hpp"
#include <array>
#include <cstdio>
#include <limits>
using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,11,12,13,14};
constexpr Context context{session,Evidence::verified,Evidence::verified,{true,true},5,8};
constexpr std::uint64_t sensor=21;
MoonrakerPatch input(std::string_view state,double c,std::uint64_t seq=1,std::uint64_t tick=10){
    return {Sample<std::string_view>{seq,tick,InputKind::value,state},
        Sample<double>{seq,tick,InputKind::value,c},sensor};
}
}
int main(){
    constexpr std::array states{std::string_view{"standby"},std::string_view{"printing"},std::string_view{"paused"},
        std::string_view{"complete"},std::string_view{"error"},std::string_view{"cancelled"}};
    constexpr std::array jobs{Job::idle,Job::printing,Job::paused,Job::complete,Job::fault,Job::cancelled};
    for(std::size_t n=0;n<states.size();++n){
        auto p=map_moonraker(input(states[n],0),sensor);
        check(p.job&&p.job->kind==InputKind::value&&p.job->value==jobs[n],"documented job mapping");
        check(p.chamber_millicelsius&&p.chamber_millicelsius->value==0,"explicit zero");
    }
    for(auto name:{"","off","ready","Printing","shutdown","printing ","cancelledx"}){
        auto p=map_moonraker(input(name,1),sensor);
        check(p.job&&p.job->kind==InputKind::invalid&&!p.job->value,"unknown state not inferred");
    }
    for(auto c:{std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity(),
                std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::max(),
                -std::numeric_limits<double>::max(),2147484.0,-2147484.0}){
        auto p=map_moonraker(input("printing",c),sensor);
        check(p.chamber_millicelsius&&p.chamber_millicelsius->kind==InputKind::invalid&&!p.chamber_millicelsius->value,"unrepresentable temperature");
    }
    constexpr std::array<double,6> degrees{0.,-0.001,23.125,-23.125,0.0005,-0.0005};
    constexpr std::array<std::int32_t,6> milli{0,-1,23125,-23125,1,-1};
    for(std::size_t n=0;n<degrees.size();++n){
        auto p=map_moonraker(input("standby",degrees[n]),sensor);
        check(p.chamber_millicelsius&&p.chamber_millicelsius->value==milli[n],"unit conversion");
    }
    for(unsigned k=0;k<256;++k){
        auto in=input("printing",10);
        in.print_stats_state->kind=static_cast<InputKind>(k);in.temperature_celsius->kind=static_cast<InputKind>(k);
        auto p=map_moonraker(in,sensor);
        check(p.job&&p.chamber_millicelsius&&(p.job->kind==InputKind::value)==(k==0)&&
              (p.chamber_millicelsius->kind==InputKind::value)==(k==0),"closed typed input kinds");
        in.print_stats_state->value.reset();in.temperature_celsius->value.reset();
        p=map_moonraker(in,sensor);
        check(p.job&&p.chamber_millicelsius&&(p.job->kind==InputKind::null_value)==(k==1)&&
              (p.chamber_millicelsius->kind==InputKind::null_value)==(k==1),"null distinct");
    }
    // Verify output provenance and optional absence independently of conversion.
    for(unsigned mask=0;mask<8;++mask){
        auto candidate=input("printing",23.125,17,29);
        candidate.temperature_celsius->sequence=31;
        candidate.temperature_celsius->observed_at=47;
        if(!(mask&1U))candidate.print_stats_state.reset();
        if(!(mask&2U))candidate.temperature_celsius.reset();
        auto const mapped=map_moonraker(candidate,(mask&4U)?sensor:0);
        check(bool(mapped.job)==bool(mask&1U)&&
              (!mapped.job||(mapped.job->sequence==17&&mapped.job->observed_at==29&&
               mapped.job->kind==InputKind::value&&mapped.job->value==Job::printing)),
              "job presence and exact provenance");
        check(bool(mapped.chamber_millicelsius)==((mask&6U)==6U)&&
              (!mapped.chamber_millicelsius||(mapped.chamber_millicelsius->sequence==31&&
               mapped.chamber_millicelsius->observed_at==47&&
               mapped.chamber_millicelsius->kind==InputKind::value&&
               mapped.chamber_millicelsius->value==23125)),
              "temperature presence and exact provenance");
    }
        Observer o;check(o.begin(context,10),"start");
    auto r=o.apply(session,map_moonraker(input("printing",23.125),sensor),10);
    check(r.job==FieldResult::accepted&&r.chamber_temperature==FieldResult::accepted,"mapped input");
    auto in=input("cancelled",99,2,12);in.temperature_sensor=22;
    r=o.apply(session,map_moonraker(in,sensor),12);auto v=o.observe(12);
    check(r.job==FieldResult::accepted&&r.chamber_temperature==FieldResult::omitted,"different sensor ignored");
    check(v.job.value==Job::cancelled&&v.chamber_millicelsius.value==23125&&v.chamber_millicelsius.observed_at==10,"independent observation");
    check(!map_moonraker(in,0).chamber_millicelsius,"no selected sensor");
    v=o.observe(18);
    check(v.job.state==FieldState::stale&&v.chamber_millicelsius.state==FieldState::stale,"no refresh from other sensor");
    o.retire();auto c=context;c.session.generation=2;check(o.begin(c,18),"reconnect");
    r=o.apply(c.session,map_moonraker(input("printing",30,3,17),sensor),18);
    check(r.job==FieldResult::ignored&&r.chamber_temperature==FieldResult::ignored,"pre-session observation");
    v=o.observe(18);check(v.job.state==FieldState::missing&&v.chamber_millicelsius.state==FieldState::missing,"no stale reconnect data");
    std::printf("THERMION_MOONRAKER_MAPPING_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
