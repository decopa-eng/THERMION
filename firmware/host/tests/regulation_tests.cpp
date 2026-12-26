#include "thm/mock_regulation.hpp"
#include <algorithm>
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
    expect(r.evaluate(input(3,10,-90)),S::calculated_mock,100,20,"upper saturation no windup");
    expect(r.evaluate(input(4,10,-90)),S::calculated_mock,100,20,"repeat saturation");
    expect(r.evaluate(input(5,10,15)),S::calculated_mock,5,15,"unwind");
    expect(r.evaluate(input(6,10,110)),S::calculated_mock,0,0,"lower saturation drains integral");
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
    expect(extreme.evaluate(input(2000,10000,10000)),S::calculated_mock,0,0,"zero extreme error");
    MockRegulation nearmax(cfg);
    auto const max=std::numeric_limits<Tick>::max();
    expect(nearmax.evaluate(input(max-1)),S::baseline,0,0,"max tick baseline");
    expect(nearmax.evaluate(input(max)),S::calculated_mock,30,10,"max tick interval");
    expect(nearmax.evaluate(input(0)),S::terminal_clock,0,0,"wrap rejected");
    MockRegulation reference(cfg);
    expect(reference.evaluate(input(0)),S::baseline,0,0,"reference baseline");
    expect(reference.evaluate(input(1)),S::calculated_mock,30,10,"reference accumulation");
    expect(reference.evaluate(input(2,20)),S::baseline,0,0,"reference change clears integral");
    expect(reference.evaluate(input(3,20)),S::calculated_mock,60,20,"new reference isolated");
    expect(reference.evaluate(input(4,0)),S::baseline,0,0,"reference decrease resets");
    MockRegulation negative({10000,10000,10000,1000});
    expect(negative.evaluate(input(0,-10000,10000)),S::baseline,0,0,"negative extreme baseline");
    expect(negative.evaluate(input(1000,-10000,10000)),S::calculated_mock,0,0,"negative extreme");
    // Independent 64-bit reference for the original dimensionless arithmetic.
    // Exercise saturation, unwinding, zero/max gains and long intervals
    // over consecutive samples without changing the admitted reference.
    for(auto kp:{0,1,9999,10000}) for(auto ki:{0,1,9999,10000})
    for(auto ceiling:{1,9999,10000}) for(auto ref:{-10000,0,10000})
    for(Tick dt:{Tick{1},Tick{999},Tick{1000}}) {
        MockRegulation candidate({kp,ki,ceiling,1000});
        Tick tick=0;
        std::int64_t integral=0;
        auto const upper=static_cast<std::int64_t>(ceiling);
        expect(candidate.evaluate(input(tick,ref,0)),S::baseline,0,0,"arithmetic reference baseline");
        for(auto observation:{-10000,-1,0,1,10000,0,-10000}) {
            tick+=dt;
            auto const error=static_cast<std::int64_t>(ref)-observation;
            auto const proportional=error*kp;
            auto const next=std::clamp(integral+error*ki*static_cast<std::int64_t>(dt),std::int64_t{0},upper);
            if(!(proportional+next>upper&&next>integral)) integral=next;
            auto const expected=std::clamp(proportional+integral,std::int64_t{0},upper);
            expect(candidate.evaluate(input(tick,ref,observation)),S::calculated_mock,
                   static_cast<std::int32_t>(expected),integral,"64-bit reference parity");
        }
    }
    using B=NumericBoundaryStatus;
    constexpr MockSensorConfig sc{11,22,{1,2,3},10,2};
    constexpr NumericSnapshotConfig bc{cfg,sc,7};
    auto sample=[&](Tick t,std::uint64_t seq) {
        NumericSnapshotInput in{};
        in.now=t;in.config_generation=7;in.mode={MockIntent::local_auto,2,true,false,t+10};
        in.reference=10;in.safety_clear=true;
        in.control.status=SnapshotStatus::coherent_mock;
        in.control.context={sc.epoch,t};
        in.control.channels={FilteredMockChannel{SensorRole::chamber,11,sc.epoch,seq,seq,t,3,{},{}},
            FilteredMockChannel{SensorRole::element,22,sc.epoch,seq,seq,t,4,{},{}}};
        return in;
    };
    auto boundary_check=[&](MockRegulationBoundary& obj,NumericSnapshotInput const& in,B status,char const* label) {
        auto const out=obj.evaluate(in);
        check(out.status==status&&out.numeric.bounded_coordinate==0&&out.numeric.integral==0,label);
    };
    MockRegulationBoundary boundary(bc);
    auto s=sample(1,1);
    boundary_check(boundary,s,B::inhibited,"valid pair still denied");
    boundary_check(boundary,s,B::replay_or_order,"duplicate rejected");
    s=sample(2,2);s.mode.intent=MockIntent::stopped;
    boundary_check(boundary,s,B::mode_ineligible,"STOP consumes pair");
    s.mode.intent=MockIntent::local_auto;++s.mode.generation;
    boundary_check(boundary,s,B::replay_or_order,"STOP cannot renew sample");
    s=sample(3,3);s.mode.generation=3;
    boundary_check(boundary,s,B::inhibited,"new pair denied");
    s=sample(4,4);
    boundary_check(boundary,s,B::invalid_context,"retired mode generation");
    s.mode.generation=3;
    boundary_check(boundary,s,B::inhibited,"retired generation did not consume");
    for(unsigned k=0;k<17;++k) {
        MockRegulationBoundary obj(bc);
        auto v=sample(20,2);
        B reason=B::invalid_sample;
        switch(k){
        case 0:v.config_generation=8;reason=B::invalid_context;break;
        case 1:v.control.context.evaluated_at=19;reason=B::invalid_context;break;
        case 2:v.control.context.epoch.reset();reason=B::invalid_context;break;
        case 3:v.control.status=SnapshotStatus::incoherent;reason=B::invalid_context;break;
        case 4:v.control.channels[0].reset();break;
        case 5:v.control.channels[0]->channel_id=22;break;
        case 6:v.control.channels[1]->role=SensorRole::chamber;break;
        case 7:++v.control.channels[0]->epoch.calibration;break;
        case 8:v.control.channels[0]->sequence=0;break;
        case 9:v.control.channels[0]->observed_at=21;break;
        case 10:v.control.channels[0]->observed_at=9;break;
        case 11:++v.control.channels[1]->cohort;break;
        case 12:v.control.channels[1]->observed_at=17;break;
        case 13:v.control.channels[0]->predecessor_sequence=1;break;
        case 14:v.control.channels[0]->predecessor_sequence=1;v.control.channels[0]->predecessor_time=9;break;
        case 15:v.control.channels[0]->synthetic_mean=10001;break;
        case 16:v.control.channels[0]->predecessor_sequence=2;v.control.channels[0]->predecessor_time=19;break;
        }
        boundary_check(obj,v,reason,"invalid provenance");
        boundary_check(obj,sample(20,2),B::inhibited,"invalid pair does not consume");
    }
    for(unsigned k=0;k<5;++k) {
        MockRegulationBoundary obj(bc);
        auto v=sample(1,1);
        if(k==0)v.mode.intent=MockIntent::user_fan;
        if(k==1)v.mode.ready=false;
        if(k==2)v.mode.terminal=true;
        if(k==3)v.mode.expires_at=1;
        if(k==4)v.safety_clear=false;
        boundary_check(obj,v,B::mode_ineligible,"invalid mode/safety");
    }
    MockRegulationBoundary time_boundary(bc);
    boundary_check(time_boundary,sample(2,1),B::inhibited,"clock baseline");
    boundary_check(time_boundary,sample(1,2),B::terminal_clock,"clock rollback");
    boundary_check(time_boundary,sample(3,3),B::terminal_clock,"clock remains terminal");
    auto invalid_config=bc;invalid_config.sensor.element_id=11;
    MockRegulationBoundary invalid_boundary(invalid_config);
    boundary_check(invalid_boundary,sample(1,1),B::invalid_config,"boundary config");
    // Rejected config/invalid reference must not poison the numeric
    // generation high-water mark. Verify exact inner disposition, not just zero.
    MockRegulationBoundary isolated_generation(bc);
    auto clean=sample(1,1);
    auto verified=isolated_generation.evaluate(clean);
    check(verified.status==B::inhibited&&verified.numeric.status==S::inhibited,"inner denial baseline");
    auto forged=sample(2,2);
    forged.config_generation=8;
    forged.mode.generation=std::numeric_limits<std::uint64_t>::max();
    verified=isolated_generation.evaluate(forged);
    check(verified.status==B::invalid_context&&verified.numeric.status==S::inhibited,"rejected config does not advance inner generation");
    clean=sample(2,2);
    verified=isolated_generation.evaluate(clean);
    check(verified.status==B::inhibited&&verified.numeric.status==S::inhibited,"valid generation survives rejected config");
    forged=sample(3,3);
    forged.mode.generation=std::numeric_limits<std::uint64_t>::max();
    forged.reference=10001;
    verified=isolated_generation.evaluate(forged);
    check(verified.status==B::invalid_context&&verified.numeric.status==S::inhibited,"rejected reference isolated");
    clean=sample(3,3);
    verified=isolated_generation.evaluate(clean);
    check(verified.status==B::inhibited&&verified.numeric.status==S::inhibited,"valid generation survives invalid reference");
    // Invalid second channel cannot advance the first channel watermark.
    MockRegulationBoundary atomic_pair(bc);
    boundary_check(atomic_pair,sample(1,1),B::inhibited,"pair baseline");
    auto half=sample(2,2);half.control.channels[1]->sequence=1;
    boundary_check(atomic_pair,half,B::replay_or_order,"second channel replay");
    boundary_check(atomic_pair,sample(2,2),B::inhibited,"pair watermark atomic on rejection");
    // Every gate disposition is a denial, not a positive numeric outcome.
    constexpr MockGateReason reasons[]{MockGateReason::no_permit,MockGateReason::clock_invalid,
        MockGateReason::context_unavailable,MockGateReason::context_invalid,MockGateReason::context_regressed,
        MockGateReason::stop_asserted,MockGateReason::safety_fault,MockGateReason::feedback_invalid,
        MockGateReason::retired_identity,MockGateReason::retired_authority,MockGateReason::malformed_request,
        MockGateReason::expired_request,MockGateReason::replay};
    for(auto reason:reasons) {
        MockRegulationBoundary obj(bc);
        auto v=sample(1,1);v.gate={reason};
        auto const out=obj.evaluate(v);
        check(out.status==B::inhibited&&out.numeric.status==S::inhibited&&
            out.numeric.bounded_coordinate==0&&out.numeric.integral==0,"all gate reasons deny");
    }
    MockRegulationBoundary rejected_sample(bc);
    boundary_check(rejected_sample,sample(1,1),B::inhibited,"sample generation baseline");
    auto invalid_future=sample(2,2);
    invalid_future.mode.generation=std::numeric_limits<std::uint64_t>::max();
    invalid_future.control.channels[1].reset();
    boundary_check(rejected_sample,invalid_future,B::invalid_sample,"invalid pair cannot advance generation");
    auto const recovered=rejected_sample.evaluate(sample(2,2));
    check(recovered.status==B::inhibited&&recovered.numeric.status==S::inhibited,
        "valid prior generation survives invalid sample");
    std::printf("THERMION_REGULATION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
