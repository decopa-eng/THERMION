#include "thm/mock_regulation.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
using S=NumericStatus;
constexpr NumericMockConfig cfg{2,1,100,5};
constexpr NumericMockInput input(Tick t,std::int32_t ref=10,std::int32_t obs=0) {
    return {t,1,true,false,ref,obs};
}
void expect(NumericMockResult r,S status,std::int32_t value,std::int64_t integral,char const* label) {
    check(r.status==status&&r.bounded_coordinate==value&&r.integral==integral,label);
}
}
static_assert(!std::is_copy_constructible_v<MockRegulation>);
int main(){
    MockRegulation r(cfg);
    expect(r.evaluate(input(0)),S::baseline,0,0,"initial baseline");
    expect(r.evaluate(input(1)),S::calculated_mock,30,10,"synthetic arithmetic");
    expect(r.evaluate(input(2)),S::calculated_mock,40,20,"integral accumulation");
    expect(r.evaluate(input(3,100)),S::calculated_mock,100,20,"upper saturation no windup");
    expect(r.evaluate(input(4,100)),S::calculated_mock,100,20,"repeat saturation");
    expect(r.evaluate(input(5,0,5)),S::calculated_mock,5,15,"unwind");
    expect(r.evaluate(input(6,0,100)),S::calculated_mock,0,15,"lower saturation holds integral");
    auto x=input(7);x.previous_request_denied=true;
    expect(r.evaluate(x),S::inhibited,0,0,"denied request clears history");
    expect(r.evaluate(input(8)),S::baseline,0,0,"no hidden restart");
    expect(r.evaluate(input(9)),S::calculated_mock,30,10,"new step");
    x=input(10);x.eligible=false;
    expect(r.evaluate(x),S::inhibited,0,0,"ineligible clears history");
    expect(r.evaluate(input(11)),S::baseline,0,0,"recovery baseline");
    expect(r.evaluate(input(11)),S::invalid_input,0,0,"zero interval");
    expect(r.evaluate(input(12)),S::baseline,0,0,"new interval baseline");
    expect(r.evaluate(input(18)),S::invalid_input,0,0,"excess interval");
    expect(r.evaluate(input(19)),S::baseline,0,0,"after gap");
    expect(r.evaluate(input(24)),S::calculated_mock,70,50,"inclusive interval limit");
    x=input(25);x.generation=2;
    expect(r.evaluate(x),S::baseline,0,0,"generation reset");
    expect(r.evaluate(input(26)),S::invalid_input,0,0,"old generation rejected");
    x.now=27;
    expect(r.evaluate(x),S::baseline,0,0,"new generation rebaseline");
    x.now=28;x.reference=std::numeric_limits<std::int32_t>::min();
    expect(r.evaluate(x),S::invalid_input,0,0,"min range rejected");
    x.now=29;x.reference=0;x.observation=std::numeric_limits<std::int32_t>::max();
    expect(r.evaluate(x),S::invalid_input,0,0,"max range rejected");
    x=input(30);x.generation=0;
    expect(r.evaluate(x),S::invalid_input,0,0,"zero generation");
    x=input(31);x.now.reset();
    expect(r.evaluate(x),S::terminal_clock,0,0,"missing clock terminal");
    expect(r.evaluate(input(32)),S::terminal_clock,0,0,"no clock recovery");
    MockRegulation backwards(cfg);
    expect(backwards.evaluate(input(10)),S::baseline,0,0,"clock baseline");
    expect(backwards.evaluate(input(9)),S::terminal_clock,0,0,"regression");
    for(auto c:{NumericMockConfig{-1,1,100,5},NumericMockConfig{2,-1,100,5},
        NumericMockConfig{10001,1,100,5},NumericMockConfig{2,10001,100,5},
        NumericMockConfig{2,1,0,5},NumericMockConfig{2,1,10001,5},
        NumericMockConfig{2,1,100,0},NumericMockConfig{2,1,100,1001}}) {
        MockRegulation invalid(c);
        expect(invalid.evaluate(input(0)),S::invalid_config,0,0,"invalid config");
    }
    MockRegulation extreme({10000,10000,10000,1000});
    expect(extreme.evaluate(input(0,10000,-10000)),S::baseline,0,0,"domain extreme baseline");
    expect(extreme.evaluate(input(1000,10000,-10000)),S::calculated_mock,10000,0,"bounded extreme products");
    expect(extreme.evaluate(input(2000,-10000,10000)),S::calculated_mock,0,0,"negative extreme");
    MockRegulation nearmax(cfg);
    auto const max=std::numeric_limits<Tick>::max();
    expect(nearmax.evaluate(input(max-1)),S::baseline,0,0,"max tick baseline");
    expect(nearmax.evaluate(input(max)),S::calculated_mock,30,10,"max tick interval");
    expect(nearmax.evaluate(input(0)),S::terminal_clock,0,0,"wrap rejected");
    std::printf("THERMION_REGULATION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
