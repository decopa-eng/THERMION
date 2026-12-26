#include "thm/mock_deadline_health.hpp"
#include "thm/mock_deadline_input.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){
    ++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
using S=MockDeadlineStatus;
using E=MockEvidence;
constexpr MockSensorConfig cfg{11,22,{1,2,3},10,2};
constexpr auto deadline_bit=fault_bit(MockFault::deadline);
struct AdjustableClock {
    Tick value{};
    static Tick read(void const* p) noexcept{return static_cast<AdjustableClock const*>(p)->value;}
    ClockPort port() const & noexcept{return {this,read};}
    ClockPort port() const &&=delete;
};
void safety_port_check(MockDeadlinePort port,std::optional<Tick> now,bool fault){
    MockSafety safety({cfg,7,100,200});
    MockSafetyInput input{};input.now=now;input.config_generation=7;
    input.authority_generation=1;input.deadline=E::satisfied; // must be overwritten
    auto const result=evaluate_with_mock_deadline(safety,input,port);
    check(((result.current&deadline_bit)!=0)==fault&&result.inhibited(),"actual safety deadline mapping and inhibition");
}
void safety_check(MockDeadlineObservation const& o,std::optional<Tick> now,bool fault){
    // Deliberately malformed provider observations exercise consumer validation.
    auto candidate=o;
    safety_port_check({&candidate,[](void* p) noexcept{return *static_cast<MockDeadlineObservation*>(p);}},now,fault);
}
}
static_assert(!std::is_copy_constructible_v<MockDeadlineHealth>);
static_assert(!std::is_move_constructible_v<MockDeadlineHealth>);
int main(){
    ManualClock clock;
    MockDeadlineHealth witness(clock.port(),5);
    auto const missing=witness.observe();
    check(missing.status==S::missing&&!missing.completed_at&&missing.evaluated_at==0,"missing completion");
    safety_check(missing,0,true);
    check(clock.advance(2),"advance");
    auto const timely=witness.complete();
    check(timely.status==S::timely&&timely.completed_at==2&&timely.evaluated_at==2,"explicit timely completion");
    safety_check(timely,2,false);
    safety_port_check(witness.port(),2,false);
    check(clock.advance(2),"advance again");
    auto const repeated=witness.complete();
    check(repeated.status==S::timely&&repeated.completed_at==2&&repeated.evaluated_at==4,"duplicate cannot refresh completion");
    safety_check(timely,4,true);
    safety_check(repeated,4,false);
    check(clock.advance(1),"exclusive boundary");
    auto const expired=witness.observe();
    check(expired.status==S::expired&&expired.completed_at==2,"timely history expires");
    safety_check(expired,5,true);
    safety_port_check(witness.port(),5,true);
    MockDeadlineHealth missed(clock.port(),5);
    auto const late=missed.complete();
    check(late.status==S::late&&!late.completed_at,"completion at deadline cannot repair");
    check(mock_deadline_evidence(late,5)==E::failed,"late distinct from unknown");
    safety_check(late,5,true);
    check(clock.advance(1),"post deadline");
    check(missed.complete().status==S::late,"late completion stays late");
    MockDeadlineHealth invalid({},5),zero(clock.port(),0);
    check(invalid.complete().status==S::invalid&&invalid.observe().status==S::invalid,"unavailable time terminal");
    check(zero.observe().status==S::invalid,"zero window invalid");
    safety_check(invalid.observe(),6,true);
    AdjustableClock adjustable{3};
    MockDeadlineHealth regressed(adjustable.port(),10);
    check(regressed.complete().status==S::timely,"regression setup");
    adjustable.value=2;
    check(regressed.observe().status==S::invalid,"regressed clock");
    adjustable.value=9;
    check(regressed.complete().status==S::invalid,"regression terminal");
    safety_check(regressed.observe(),9,true);
    // Revisit the cached completion tick after provider invalidation. A live
    // evaluation must not revive an otherwise well-formed historical value.
    adjustable.value=3;
    safety_port_check(regressed.port(),3,true);
    safety_port_check({},3,true);
    safety_port_check({nullptr,[](void*) noexcept{return MockDeadlineObservation{};}},3,true);
    safety_port_check({&adjustable,nullptr},3,true);
    auto forged=timely;
    forged.completed_at.reset();safety_check(forged,2,true);
    forged=timely;forged.completed_at=3;safety_check(forged,2,true);
    forged=timely;forged.exclusive_deadline=2;safety_check(forged,2,true);
    forged=timely;forged.evaluated_at.reset();safety_check(forged,2,true);
    forged=timely;forged.status=static_cast<S>(255);safety_check(forged,2,true);
    safety_check(timely,std::nullopt,true);
    constexpr auto max=std::numeric_limits<Tick>::max();
    AdjustableClock boundary{max-1};
    MockDeadlineHealth end(boundary.port(),max);
    auto const last=end.complete();
    check(last.status==S::timely&&last.completed_at==max-1,"last representable timely tick");
    safety_check(last,max-1,false);
    boundary.value=max;
    check(end.observe().status==S::expired,"maximum tick expires without overflow");
    safety_check(end.observe(),max,true);
    std::printf("THERMION_DEADLINE_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
