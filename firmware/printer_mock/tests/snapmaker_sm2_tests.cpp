#include "snapmaker_sm2_status.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,61,62,63,64};
constexpr Sm2Scope scope{session,SnapmakerFamily::sm2,Sm2Representation::controller_screen_status,
    Evidence::verified,5};
Sm2Sample sample(std::uint8_t code=0,std::uint64_t seq=1,std::uint64_t tick=10){
    return {session,seq,tick,Evidence::verified,Evidence::verified,code};
}
constexpr auto observed=Sm2Result::observed;
constexpr auto retired=Sm2Result::retired;
template<class T> concept HasJob=requires(T v){v.job;};
template<class T> concept HasChamber=requires(T v){v.chamber_millicelsius;};
}
int main(){
    static_assert(!HasJob<Sm2View> && !HasChamber<Sm2View>);
    static_assert(!std::is_copy_constructible_v<Sm2StatusObserver>);
    Sm2StatusObserver o;
    check(!o.observe(10).session,"unavailable");
    check(o.begin(scope,10),"qualified scope");
    check(o.observe(10).screen.state==FieldState::missing,"no fabricated default");
    check(o.apply(sample(),10)==observed,"zero code observed");
    auto v=o.observe(10);
    check(v.screen.value==Sm2CoarseState::unclassified,"zero never idle/off");
    check(o.apply(sample(3,2,11),11)==observed,"work group");
    check(o.observe(11).screen.value==Sm2CoarseState::work_or_transition,"work remains coarse");
    check(o.apply(sample(4,3,12),12)==observed,"pause group");
    check(o.observe(12).screen.value==Sm2CoarseState::pause_or_transition,"pause remains coarse");
    check(o.observe(16).screen.state==FieldState::value,"before expiry");
    v=o.observe(17);
    check(v.screen.state==FieldState::stale&&!v.screen.value&&v.screen.observed_at==12,"silence expires");
    check(o.apply(sample(255,4,17),17)==observed,"unknown code recorded");
    v=o.observe(17);
    check(v.screen.state==FieldState::invalid&&!v.screen.value,"unknown not interpreted");
    check(o.apply(sample(3,4,17),17)==retired&&!o.observe(17).session,"duplicate retires");
    check(!o.begin(scope,17),"retired generation not reused");
    auto next=scope;next.session.generation=2;
    check(o.begin(next,17),"new generation");
    check(o.apply(sample(3,99,1),1)==Sm2Result::ignored,"old scope cannot regress clock");
    check(o.apply(sample(3,99,99),99)==Sm2Result::ignored,"old scope cannot advance clock");
    check(o.observe(17).screen.state==FieldState::missing,"no stale inheritance");
    auto p=sample(3,1,17);p.session=next.session;
    check(o.apply(p,17)==observed,"new session");
    check(o.apply(p,16)==retired&&!o.observe(17).session,"current clock regression");
    for(unsigned raw=0;raw<256;++raw){
        Sm2StatusObserver a;check(a.begin(scope,10),"raw start");
        check(a.apply(sample(static_cast<std::uint8_t>(raw)),10)==observed,"raw accepted as observation");
        auto const w=a.observe(10);
        bool const known=raw==0||raw==3||raw==4;
        check(w.screen.state==(known?FieldState::value:FieldState::invalid),"closed screen inventory");
        check(w.screen.value.has_value()==known,"no unknown value");
        Sm2StatusObserver b;auto s=scope;s.family=static_cast<SnapmakerFamily>(raw);
        check(b.begin(s,10)==(s.family==SnapmakerFamily::sm2),"closed family");
        Sm2StatusObserver c;s=scope;s.representation=static_cast<Sm2Representation>(raw);
        check(c.begin(s,10)==(s.representation==Sm2Representation::controller_screen_status),"closed representation");
        Sm2StatusObserver d;s=scope;s.qualified=static_cast<Evidence>(raw);
        check(d.begin(s,10)==(s.qualified==Evidence::verified),"closed qualification");
    }
    for(unsigned mode=0;mode<8;++mode){
        Sm2StatusObserver a;check(a.begin(scope,10),"negative start");
        check(a.apply(sample(3),10)==observed,"negative baseline");
        auto r=sample(4,2,11);
        switch(mode){
            case 0:r.integrity=Evidence::unknown;break;
            case 1:r.status_available=Evidence::rejected;break;
            case 2:r.sequence=0;break;
            case 3:r.sequence=1;break;
            case 4:r.observed_at=9;break;
            case 5:r.observed_at=12;break;
            case 6:r.integrity=static_cast<Evidence>(255);break;
            case 7:r.status_available=static_cast<Evidence>(255);break;
        }
        check(a.apply(r,11)==retired&&!a.observe(11).session,"invalid current evidence clears");
    }
    for(unsigned mode=0;mode<6;++mode){
        Sm2StatusObserver a;auto s=scope;
        switch(mode){
            case 0:s.session.generation=0;break;
            case 1:s.session.provider=0;break;
            case 2:s.session.peer=0;break;
            case 3:s.session.model=0;break;
            case 4:s.session.firmware=0;break;
            case 5:s.max_age=0;break;
        }
        check(!a.begin(s,10),"incomplete scope");
    }
    auto const max=std::numeric_limits<std::uint64_t>::max();
    Sm2StatusObserver a;check(a.begin(scope,max-5),"wide time start");
    check(a.apply(sample(4,max,max-5),max-5)==observed,"maximum sequence");
    check(a.observe(max).screen.state==FieldState::stale,"no age wrap");
    check(a.apply(sample(3,1,max),max)==retired,"no sequence wrap");
    std::printf("THERMION_SNAPMAKER_SM2_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
