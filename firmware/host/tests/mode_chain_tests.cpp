#include "thm/manual_clock.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_output_gate.hpp"
#include "thm/mock_modes.hpp"
#include "thm/mock_regulation.hpp"
#include "thm/mock_heater.hpp"
#include "thm/mock_fan.hpp"
#include <cstdio>
#include <type_traits>
#include <utility>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label) {
    ++checks;
    if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr MockSensorConfig sensor_config{11,22,{1,2,3},10,2};
constexpr MockSafetyConfig safety_config{sensor_config,7,100,200};
constexpr auto good=MockEvidence::satisfied;
constexpr auto a=SensorRole::chamber,b=SensorRole::element;
constexpr auto valid=SampleStatus::valid;
using R=MockGateReason;
using M=ModeResult;
constexpr bool has(MockFaultMask m,MockFault f) noexcept {return (m&fault_bit(f))!=0;}
MockObservation observation(SensorRole role,std::uint64_t seq,Tick t,
                            Acquisition status=Acquisition::valid) noexcept {
    return {role,role==a?11U:22U,sensor_config.epoch,seq,seq,t,status,17,2};
}
// Serialized test-only composition; current state is supplied by the root,
// never by the intent or output request. All output results are denials.
class ModeChain final {
    ManualClock clock_{};
    mutable MockSensor sensor_{sensor_config};
    mutable MockSafety safety_{safety_config};
    MockModes modes_{7};
    bool available_{true};
    bool local_available_{true};
    bool gate_clock_fault_{};
    bool gate_terminal_{};
    bool gate_identity_fault_{};
    MockEvidence cooling_{good};
    mutable MockSafetyDecision last_{};
    MockOutputGate gate_{{this,gate_time},{this,read}};
    MockRegulationBoundary regulation_{{{2,1,100,5},sensor_config,7}};
    MockHeater heater_{{7,sensor_config.epoch}};
    MockFan fan_{{7,sensor_config.epoch}};
    static Tick gate_time(void const* p) noexcept {
        auto const& self=*static_cast<ModeChain const*>(p);
        return self.gate_clock_fault_?0:*self.clock_.port().now();
    }
    [[nodiscard]] MockGateIdentity identity() const noexcept {
        auto const gen=modes_.view().generation;
        return {7,gen,sensor_config.epoch,gen};
    }
    [[nodiscard]] MockSafetyInput input() const noexcept {
        auto const now=clock_.port().now();
        auto const view=modes_.view();
        return {now,local_available_?sensor_.snapshot(now):MockSnapshot{},7,view.generation,view.stop_asserted(),
                good,cooling_,good,good,good,good};
    }
    [[nodiscard]] ModeEvidence evidence() const noexcept {
        return {clock_.port().now(),7,available_&&local_available_&&!gate_terminal_,last_.current==0&&last_.latched==0};
    }
    static std::optional<MockGateContext> read(void const* p) noexcept {
        auto const& self=*static_cast<ModeChain const*>(p);
        if(!self.available_) return std::nullopt;
        auto const in=self.input();
        self.last_=self.safety_.evaluate(in);
        auto id=self.identity();
        if(self.gate_identity_fault_) id.revision=1;
        return MockGateContext{id,in.now,self.last_,self.cooling_};
    }
    void refresh() noexcept {
        // Local protection does not depend on gate availability/disposition.
        last_=safety_.evaluate(input());
        (void)modes_.observe(evidence());
        last_=safety_.evaluate(input());
    }
    [[nodiscard]] MockGateResult reconcile(MockGateResult r) noexcept {
        if(r.reason==R::clock_invalid || r.reason==R::context_regressed) {
            gate_terminal_=true;
            refresh(); // revoke the mode even if the gate never reads context again
        }
        return r;
    }
public:
    ModeChain() noexcept {(void)inspect();}
    ModeChain(ModeChain const&)=delete;
    ModeChain& operator=(ModeChain const&)=delete;
    [[nodiscard]] ModeView view() const noexcept {return modes_.view();}
    [[nodiscard]] MockSafetyDecision decision() const noexcept {return last_;}
    [[nodiscard]] MockGateResult inspect() noexcept {refresh();return reconcile(gate_.observe());}
    [[nodiscard]] MockGateRequest output(std::uint64_t seq,Tick expiry) const noexcept {
        return {identity(),seq,expiry};
    }
    [[nodiscard]] ModeRequest intent(MockIntent mode=MockIntent::manual_heat,Tick expiry=20) const noexcept {
        return {mode,MockSource::local,view().generation,1,expiry};
    }
    [[nodiscard]] ModeResult submit(ModeRequest const& command) noexcept {
        (void)inspect();
        auto const result=modes_.submit(command,evidence());
        (void)inspect();
        return result;
    }
    [[nodiscard]] MockGateResult request(MockGateRequest const& r) noexcept {
        refresh();return reconcile(gate_.submit(r));
    }
    void stop() noexcept {modes_.stop();(void)inspect();}
    void available(bool value) noexcept {available_=value;(void)inspect();}
    void local_available(bool value) noexcept {local_available_=value;(void)inspect();}
    void fail_gate_identity() noexcept {gate_identity_fault_=true;(void)inspect();}
    [[nodiscard]] NumericBoundaryResult regulate(std::int32_t ref=10) noexcept {
        auto const denied=inspect();
        auto const now=clock_.port().now();
        return regulation_.evaluate({now,7,modes_.view(),
            local_available_?sensor_.control_snapshot(now):MockControlSnapshot{},ref,
            last_.current==0&&last_.latched==0,denied});
    }
    [[nodiscard]] std::pair<HeaterIntentView,FanIntentView> thermal(
            ProtectiveCoolingAssessment const& protective) noexcept {
        auto const denied=inspect();
        auto const now=clock_.port().now();
        ThermalMockContext ctx{now,now,identity(),modes_.view(),last_,denied,cooling_,good};
        return {heater_.evaluate(ctx),fan_.evaluate(ctx,protective,now)};
    }
    void fail_gate_clock() noexcept {gate_clock_fault_=true;(void)inspect();}
    void cooling(MockEvidence value) noexcept {cooling_=value;(void)inspect();}
    [[nodiscard]] bool advance(Tick delta) noexcept {
        if(!clock_.advance(delta))return false;
        (void)inspect();return true;
    }
    [[nodiscard]] bool pair(std::uint64_t seq,Tick time) noexcept {
        auto const now=clock_.port().now();
        auto const x=sensor_.submit(observation(a,seq,time),now);
        auto const y=sensor_.submit(observation(b,seq,time),now);
        (void)inspect();return x==valid&&y==valid;
    }
    [[nodiscard]] SampleStatus fault(std::uint64_t seq,Tick time) noexcept {
        auto const result=sensor_.submit(observation(a,seq,time,Acquisition::open_circuit),clock_.port().now());
        (void)inspect();return result;
    }
    [[nodiscard]] MockAcknowledge acknowledge(std::uint64_t incident) noexcept {
        refresh();
        if(!available_) return MockAcknowledge::refused;
        auto const result=safety_.acknowledge(input(),incident);
        (void)inspect();return result;
    }
};
static_assert(!std::is_copy_constructible_v<ModeChain>);
void expect(MockGateResult r,R reason,char const* label) {
    check(r.reason==reason&&r.inhibited()&&!r.applied(),label);
}
void prepare(ModeChain& c) {
    check(c.view().stop_asserted()&&!c.view().ready,"startup stopped");
    check(c.pair(1,0),"initial raw pair");
    check(c.decision().current==0&&c.decision().latched!=0,"startup latch remains");
    check(c.acknowledge(c.decision().incident)==MockAcknowledge::cleared_without_rearm,"startup acknowledgement");
    check(c.view().ready&&c.view().stop_asserted(),"ready but stopped");
}
}
int main() {
    ModeChain c;
    auto premature=c.intent();
    prepare(c);
    check(c.submit(premature)==M::stale_generation,"old readiness generation");
    auto cmd=c.intent(MockIntent::manual_heat);
    check(c.submit(cmd)==M::admitted_mock,"local mode intent admitted");
    auto pending=c.output(1,20);
    expect(c.request(pending),R::no_permit,"healthy chain denies physical output");
    expect(c.request(pending),R::replay,"output replay");
    check(c.advance(1),"fault tick");
    check(c.fault(2,1)==SampleStatus::open_circuit,"raw fault");
    check(c.view().stop_asserted()&&!c.view().ready,"actual mode owner revokes on raw fault");
    check(has(c.decision().latched,MockFault::sensor_open),"fault latched");
    expect(c.request(pending),R::stop_asserted,"fault revocation reaches gate");
    check(c.advance(1)&&c.pair(3,2),"fresh pair");
    check(c.view().stop_asserted()&&!c.view().ready,"latch prevents mode recovery");
    check(c.acknowledge(c.decision().incident)==MockAcknowledge::cleared_without_rearm,"explicit acknowledgement");
    check(c.view().ready&&c.view().stop_asserted(),"acknowledge never resumes mode");
    check(c.submit(cmd)==M::stale_generation,"pre-fault command retired");
    check(c.submit(c.intent(MockIntent::user_fan))==M::admitted_mock,"fresh distinct intent only");
    expect(c.request(pending),R::retired_identity,"pre-fault output retired");
    auto pre_stop=c.output(1,20);
    expect(c.request(pre_stop),R::no_permit,"new identity still denied");
    c.stop();
    expect(c.request(pre_stop),R::stop_asserted,"same tick local STOP");
    check(c.submit(c.intent(MockIntent::drying))==M::admitted_mock,"fresh command required after STOP");
    expect(c.request(pre_stop),R::retired_identity,"pre-STOP output retired");
    auto before_loss=c.intent();
    c.available(false);
    check(c.view().stop_asserted()&&!c.view().ready,"source loss revokes intent");
    expect(c.request(pre_stop),R::context_unavailable,"unavailable gate context");
    c.available(true);
    check(c.view().ready&&c.view().stop_asserted(),"source recovery not rearm");
    check(c.submit(before_loss)==M::stale_generation,"pre-loss intent retired");
    check(c.submit(c.intent(MockIntent::local_auto,4))==M::admitted_mock,"new timed intent");
    expect(c.request(c.output(1,20)),R::no_permit,"post-loss fresh generation denied");
    check(c.advance(2),"expiry tick");
    check(c.view().stop_asserted()&&!c.view().expires_at,"mode expiry observed without output request");
    expect(c.inspect(),R::stop_asserted,"expiry STOP at gate");
    check(c.submit(c.intent(MockIntent::manual_heat,20))==M::admitted_mock,"explicit command after expiry");
    c.cooling(MockEvidence::failed);
    check(c.view().stop_asserted()&&!c.view().ready&&has(c.decision().latched,MockFault::cooling),"cooling fault revokes mode");
    c.cooling(good);
    check(c.view().stop_asserted()&&!c.view().ready,"cooling recovery cannot rearm");
    ModeChain terminal;prepare(terminal);
    check(terminal.submit(terminal.intent())==M::admitted_mock,"terminal setup");
    auto retired=terminal.output(1,20);
    check(terminal.advance(1),"gate time baseline");
    terminal.fail_gate_clock();
    expect(terminal.inspect(),R::clock_invalid,"terminal gate failure");
    check(terminal.view().stop_asserted()&&!terminal.view().ready,"terminal gate revokes intent");
    check(terminal.submit(terminal.intent())==M::unavailable,"terminal gate blocks new intent");
    check(terminal.advance(1)&&terminal.fault(2,2)==SampleStatus::open_circuit,"local raw fault after gate failure");
    check(has(terminal.decision().latched,MockFault::sensor_open),"local fault survives terminal gate");
    check(terminal.advance(1)&&terminal.pair(3,3),"local recovery after gate failure");
    check(terminal.acknowledge(terminal.decision().incident)==MockAcknowledge::cleared_without_rearm,"local acknowledgement possible");
    check(terminal.view().stop_asserted()&&!terminal.view().ready,"acknowledgement cannot restore terminal gate");
    expect(terminal.request(retired),R::clock_invalid,"retired terminal output");
    ModeChain missing;prepare(missing);
    check(missing.submit(missing.intent())==M::admitted_mock,"local loss setup");
    auto prior=missing.intent();
    missing.local_available(false);
    check(missing.view().stop_asserted()&&!missing.view().ready&&has(missing.decision().latched,MockFault::snapshot),"local provider loss revokes");
    missing.local_available(true);
    check(missing.view().stop_asserted()&&!missing.view().ready,"local recovery retains latch");
    check(missing.acknowledge(missing.decision().incident)==MockAcknowledge::cleared_without_rearm,"local recovery acknowledgement");
    check(missing.submit(prior)==M::stale_generation,"old local intent retired");
    check(missing.view().stop_asserted()&&missing.view().ready,"local recovery still stopped");
    ModeChain identity_fault;prepare(identity_fault);
    check(identity_fault.submit(identity_fault.intent())==M::admitted_mock,"identity failure setup");
    identity_fault.fail_gate_identity();
    expect(identity_fault.inspect(),R::context_regressed,"terminal identity regression");
    check(identity_fault.view().stop_asserted()&&!identity_fault.view().ready,"identity failure retires intent");
    check(identity_fault.submit(identity_fault.intent())==M::unavailable,"identity failure prevents new intent");
    using B=NumericBoundaryStatus;
    ModeChain numeric;prepare(numeric);
    auto check_numeric=[&](B status,char const* label) {
        auto const value=numeric.regulate();
        check(value.status==status&&value.numeric.bounded_coordinate==0&&value.numeric.integral==0,label);
    };
    check(numeric.submit(numeric.intent(MockIntent::local_auto))==M::admitted_mock,"numeric AUTO intent");
    check_numeric(B::inhibited,"fresh filtered pair gate denied");
    check_numeric(B::replay_or_order,"same actual pair rejected");
    check(numeric.advance(1)&&numeric.pair(2,1),"new actual filtered pair");
    check_numeric(B::inhibited,"new filtered pair still denied");
    numeric.stop();
    check(numeric.advance(1)&&numeric.pair(3,2),"new pair while stopped");
    check_numeric(B::mode_ineligible,"STOP prevents numeric admission");
    check(numeric.submit(numeric.intent(MockIntent::local_auto))==M::admitted_mock,"new diagnostic AUTO");
    check_numeric(B::replay_or_order,"mode switch cannot renew old pair");
    check(numeric.advance(1)&&numeric.fault(4,3)==SampleStatus::open_circuit,"raw fault after filtered pair");
    check_numeric(B::invalid_context,"fault excludes filtered control");
    check(numeric.view().stop_asserted()&&has(numeric.decision().latched,MockFault::sensor_open),"raw safety independent of numeric");
    using D=IntentDisposition;
    using P=CoolingDisposition;
    ModeChain thermal;prepare(thermal);
    ProtectiveCoolingAssessment need{7,sensor_config.epoch,0,CoolingNeed::required_mock,good,good,good};
    auto witness=[&](D h,D f,P p,char const* label) {
        auto const result=thermal.thermal(need);
        check(result.first.disposition==h&&result.second.user==f&&result.second.protective==p&&
            !result.first.applied()&&!result.second.applied(),label);
    };
    witness(D::stopped,D::stopped,P::recorded_denied,"startup STOP independent protective assessment");
    check(thermal.submit(thermal.intent())==M::admitted_mock,"thermal intent setup");
    witness(D::recorded_denied,D::mode_ineligible,P::recorded_denied,"manual intent no output");
    thermal.stop();
    witness(D::stopped,D::stopped,P::recorded_denied,"local STOP preserves protective assessment");
    check(thermal.submit(thermal.intent(MockIntent::user_fan))==M::admitted_mock,"user fan setup");
    witness(D::mode_ineligible,D::recorded_denied,P::recorded_denied,"user and protective distinct");
    check(thermal.advance(1),"new assessment tick");
    witness(D::mode_ineligible,D::recorded_denied,P::assessment_required,"old protective assessment not refreshed by fan");
    need.evaluated_at=1;
    check(thermal.fault(2,1)==SampleStatus::open_circuit,"thermal raw fault");
    witness(D::stopped,D::stopped,P::recorded_denied,"raw fault stops user intent independent assessment");
    need.fault_compatibility=MockEvidence::unknown;
    witness(D::stopped,D::stopped,P::prerequisites_missing,"protective fault condition unqualified");
    thermal.available(false);
    witness(D::stopped,D::stopped,P::prerequisites_missing,"source loss does not erase protective need");
    auto unavailable_view=thermal.thermal(need);
    check(unavailable_view.second.observed_need==CoolingNeed::required_mock&&
        !unavailable_view.second.observed_rotation()&&!unavailable_view.second.observed_airflow()&&
        !unavailable_view.second.applied(),"unavailable context retains known need without invented feedback");
    std::printf("THERMION_MODE_CHAIN_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
