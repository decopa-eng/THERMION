#include "thm/manual_clock.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_output_gate.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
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
constexpr bool has(MockFaultMask m,MockFault f) noexcept {return (m&fault_bit(f))!=0;}
MockObservation observation(SensorRole role,std::uint64_t seq,Tick time,
                            Acquisition status=Acquisition::valid) noexcept {
    return {role,role==a?11U:22U,sensor_config.epoch,seq,seq,time,status,17,2};
}
// Test-only composition root. All providers and members have stable lifetime.
// No copied snapshot accepted by the gate path, no actuator, no product mode owner.
class Chain final {
    ManualClock clock_{};
    mutable MockSensor sensor_{sensor_config};
    mutable MockSafety safety_{safety_config};
    MockGateIdentity identity_{7,1,sensor_config.epoch,1};
    bool stopped_{true};
    bool available_{true};
    bool local_available_{true};
    bool gate_clock_fault_{};
    MockEvidence cooling_{};
    MockEvidence protection_{};
    MockEvidence deadline_{};
    mutable MockSafetyDecision last_{};
    MockOutputGate gate_{{this,gate_time},{this,read}};
    static Tick gate_time(void const* p) noexcept {
        auto const& self=*static_cast<Chain const*>(p);
        return self.gate_clock_fault_?0:*self.clock_.port().now();
    }
    [[nodiscard]] MockSafetyInput input() const noexcept {
        auto const now=clock_.port().now();
        return {now,local_available_?sensor_.snapshot(now):MockSnapshot{},identity_.config,identity_.authority,stopped_,
                deadline_,cooling_,protection_,good,good,good};
    }
    static std::optional<MockGateContext> read(void const* context) noexcept {
        auto const& self=*static_cast<Chain const*>(context);
        if(!self.available_) return std::nullopt;
        auto const in=self.input();
        self.last_=self.safety_.evaluate(in);
        return MockGateContext{self.identity_,in.now,self.last_,self.cooling_};
    }
public:
    Chain() noexcept { (void)inspect(); }
    Chain(Chain const&)=delete;
    Chain& operator=(Chain const&)=delete;
    [[nodiscard]] MockGateIdentity identity() const noexcept {return identity_;}
    [[nodiscard]] MockSafetyDecision decision() const noexcept {return last_;}
    [[nodiscard]] MockGateResult inspect() noexcept {
        // Local observation must precede every gate call, including terminal faults.
        last_=safety_.evaluate(input());
        return gate_.observe();
    }
    [[nodiscard]] MockGateResult request(MockGateRequest const& r) noexcept {
        last_=safety_.evaluate(input());
        return gate_.submit(r);
    }
    [[nodiscard]] bool advance(Tick amount) noexcept {
        if(!clock_.advance(amount)) return false;
        (void)inspect();
        return true;
    }
    void evidence(MockEvidence deadline,MockEvidence cooling,MockEvidence protection) noexcept {
        deadline_=deadline;cooling_=cooling;protection_=protection;
        (void)inspect();
    }
    void availability(bool available) noexcept {available_=available;(void)inspect();}
    void local_availability(bool available) noexcept {local_available_=available;(void)inspect();}
    void fail_gate_clock() noexcept {gate_clock_fault_=true;(void)inspect();}
    void stop() noexcept {stopped_=true;(void)inspect();}
    [[nodiscard]] std::array<SampleStatus,2> pair(MockObservation const& x,MockObservation const& y) noexcept {
        // Explicit serialized pair transaction, not a claim of concurrent acquisition atomicity.
        auto const now=clock_.port().now();
        auto const first=sensor_.submit(x,now);
        auto const second=sensor_.submit(y,now);
        (void)inspect();
        return {first,second};
    }
    [[nodiscard]] SampleStatus single(MockObservation const& x) noexcept {
        auto const result=sensor_.submit(x,clock_.port().now());
        (void)inspect();
        return result;
    }
    [[nodiscard]] MockAcknowledge acknowledge(std::uint64_t incident) noexcept {
        if(!available_) return MockAcknowledge::refused;
        auto const result=safety_.acknowledge(input(),incident);
        (void)inspect();
        return result;
    }
    [[nodiscard]] bool next_mock_session() noexcept {
        // This rotates only diagnostic identity, never creates a permit.
        if(!stopped_||!available_||identity_.authority==std::numeric_limits<std::uint64_t>::max()||
           identity_.revision==std::numeric_limits<std::uint64_t>::max()) return false;
        if(inspect().reason!=R::stop_asserted || last_.current!=0 || last_.latched!=0) return false;
        ++identity_.authority;++identity_.revision;stopped_=false;
        if(inspect().reason==R::no_permit) return true;
        stop();
        return false;
    }
};
static_assert(!std::is_copy_constructible_v<Chain>);
void expect(MockGateResult result,R reason,char const* label) {
    check(result.reason==reason && result.inhibited() && !result.applied(),label);
}
constexpr std::array<SampleStatus,2> pair_ok{valid,valid};
void ready(Chain& c) {
    c.evidence(good,good,good);
    check(c.pair(observation(a,1,0),observation(b,1,0))==pair_ok,"fixture pair");
    auto const decision=c.decision();
    check(decision.current==0 && decision.latched!=0,"startup fault retained");
    check(c.acknowledge(decision.incident)==MockAcknowledge::cleared_without_rearm,"startup acknowledgement");
    check(c.next_mock_session(),"new diagnostic session");
}
}
int main() {
    Chain c;
    expect(c.inspect(),R::stop_asserted,"default STOP");
    check(!c.next_mock_session(),"cannot begin without evidence");
    ready(c);
    MockGateRequest old{c.identity(),1,20};
    expect(c.request(old),R::no_permit,"healthy chain still denies");
    expect(c.request(old),R::replay,"chain duplicate");
    check(c.advance(1),"advance to fault tick");
    auto fresh=old;fresh.sequence=2;
    expect(c.request(fresh),R::no_permit,"same tick before sensor fault");
    check(c.single(observation(a,2,1,Acquisition::open_circuit))==SampleStatus::open_circuit,"raw open circuit submitted");
    check(has(c.decision().current,MockFault::sensor_open),"live safety sees new fault without request");
    fresh.sequence=3;
    expect(c.request(fresh),R::safety_fault,"same tick after fault");
    check(c.acknowledge(c.decision().incident)==MockAcknowledge::refused,"active fault cannot clear");
    check(c.advance(1),"advance to recovery");
    check(c.pair(observation(a,3,2),observation(b,3,2))==pair_ok,"fresh raw pair");
    check(c.decision().current==0&&has(c.decision().latched,MockFault::sensor_open),"fault remains latched after healthy pair");
    expect(c.request(fresh),R::safety_fault,"no automatic recovery");
    check(!c.next_mock_session(),"requires explicit STOP");
    c.stop();
    auto const incident=c.decision().incident;
    check(c.acknowledge(incident)==MockAcknowledge::cleared_without_rearm,"explicit recovery acknowledgement");
    expect(c.request(fresh),R::stop_asserted,"acknowledge leaves STOP");
    check(c.next_mock_session(),"explicit new session");
    expect(c.request(fresh),R::retired_identity,"pre-fault request retired");
    MockGateRequest next{c.identity(),1,20};
    expect(c.request(next),R::no_permit,"new identity still denies");
    c.stop(); // same tick; no request required to observe STOP
    expect(c.inspect(),R::stop_asserted,"same-tick STOP observed");
    check(c.next_mock_session(),"new session after STOP");
    expect(c.request(next),R::retired_identity,"pre-STOP request retired");
    next.identity=c.identity();
    expect(c.request(next),R::no_permit,"fresh session remains denied");
    c.availability(false);
    expect(c.inspect(),R::context_unavailable,"provider loss observed");
    check(!c.next_mock_session(),"provider loss prevents session");
    check(c.acknowledge(incident)==MockAcknowledge::refused,"provider loss prevents acknowledgement");
    c.availability(true);
    expect(c.request(next),R::retired_authority,"recovered source does not restore authority");
    c.stop();
    check(c.next_mock_session(),"explicit new session after provider recovery");
    expect(c.request(next),R::retired_identity,"retired provider request");
    next.identity=c.identity();
    check(c.advance(10),"inclusive age boundary");
    expect(c.request(next),R::no_permit,"last valid observation boundary");
    check(c.advance(1),"age expiry");
    check(has(c.decision().current,MockFault::snapshot),"age checked without request");
    next.sequence=2;
    expect(c.request(next),R::safety_fault,"stale pair inhibits");
    Chain other;ready(other);
    MockGateRequest independent{other.identity(),1,1};
    expect(other.request(independent),R::no_permit,"separate fixture unaffected");
    check(other.advance(1),"expiry tick");
    independent.sequence=2;
    expect(other.request(independent),R::expired_request,"exclusive request expiry");
    other.evidence(good,MockEvidence::failed,good);
    check(has(other.decision().current,MockFault::cooling),"feedback checked without request");
    expect(other.inspect(),R::safety_fault,"feedback interruption");
    // An interruption of the gate context is not an interruption of local
    // protection observation. An entire fault/recovery interval can occur
    // while the gate cannot receive context; the fault must survive that gap.
    Chain offline;ready(offline);
    MockGateRequest pending{offline.identity(),1,20};
    offline.availability(false);
    check(offline.advance(1),"offline time advances");
    check(offline.single(observation(b,2,1,Acquisition::short_circuit))==SampleStatus::short_circuit,
        "local acquisition while context unavailable");
    check(has(offline.decision().current,MockFault::sensor_short),"offline local current fault");
    auto const offline_incident=offline.decision().incident;
    check(offline.advance(1),"offline recovery tick");
    check(offline.pair(observation(a,3,2),observation(b,3,2))==pair_ok,"offline fresh pair");
    check(offline.decision().current==0&&has(offline.decision().latched,MockFault::sensor_short),
        "offline transient fault retained");
    check(offline.decision().incident==offline_incident,"offline incident preserved");
    expect(offline.request(pending),R::context_unavailable,"offline request denied");
    offline.availability(true);
    expect(offline.request(pending),R::safety_fault,"recovered link exposes retained local fault");
    offline.stop();
    check(!offline.next_mock_session(),"retained local fault blocks session rotation");
    check(offline.acknowledge(offline_incident)==MockAcknowledge::cleared_without_rearm,"explicit offline incident acknowledgement");
    check(offline.next_mock_session(),"new diagnostic identity after acknowledgement");
    expect(offline.request(pending),R::retired_identity,"offline old request rejected");
    Chain terminal;ready(terminal);
    check(terminal.advance(1),"terminal baseline tick");
    terminal.fail_gate_clock();
    expect(terminal.inspect(),R::clock_invalid,"gate terminal clock failure");
    check(terminal.advance(1),"local clock still advances");
    check(terminal.single(observation(a,2,2,Acquisition::open_circuit))==SampleStatus::open_circuit,"local fault after terminal gate");
    check(has(terminal.decision().current,MockFault::sensor_open),"terminal gate cannot suppress local fault");
    check(terminal.advance(1),"local recovery tick");
    check(terminal.pair(observation(a,3,3),observation(b,3,3))==pair_ok,"local pair recovers");
    check(terminal.decision().current==0&&has(terminal.decision().latched,MockFault::sensor_open),"local latch retained through terminal gate");
    terminal.stop();
    check(!terminal.next_mock_session(),"terminal gate blocks diagnostic session");
    Chain missing;ready(missing);
    missing.local_availability(false);
    check(has(missing.decision().current,MockFault::snapshot),"local provider unavailable");
    expect(missing.inspect(),R::safety_fault,"missing local data inhibits");
    missing.local_availability(true);
    check(missing.decision().current==0&&has(missing.decision().latched,MockFault::snapshot),"local provider recovery retains fault");
    std::printf("THERMION_CHAIN_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
