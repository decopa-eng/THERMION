#include "thm/foundation.hpp"
#include "thm/runtime.hpp"
#include "thm/manual_clock.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_output_gate.hpp"
#include "thm/mock_modes.hpp"
#include "thm/mock_regulation.hpp"
#include "thm/mock_heater.hpp"
#include "thm/mock_fan.hpp"
#include "thm/mock_config.hpp"
#include "thm/mock_fault_journal.hpp"
#include "thm/mock_diagnostics.hpp"
#include "thm/mock_local_ui.hpp"
#include <cstdio>
#include <type_traits>
#include <utility>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig sc{11,22,{1,2,3},10,2};
constexpr MockSafetyConfig safety_config{sc,7,100,200};
constexpr ThermalMockIdentity thermal_id{7,sc.epoch};
constexpr auto good=MockEvidence::satisfied;
constexpr auto open=fault_bit(MockFault::sensor_open);
constexpr std::uint64_t domain=42;
using R=MockGateReason;
using M=ModeResult;
using D=IntentDisposition;
using P=CoolingDisposition;
using J=FaultJournalStatus;
using C=ConfigStatus;
using E=DiagnosticSignal;
struct Store {
    ConfigRead prefs{ConfigReadStatus::record,MockConfigRecord{mock_config_schema,1,{true,1}}};
    FaultRead faults{ConfigReadStatus::record,FaultRecord{fault_record_schema,domain,1,0}};
    bool fail_preferences{},fail_faults{};
    unsigned preference_writes{},fault_writes{};
    static ConfigRead read_p(void* p) noexcept {return static_cast<Store*>(p)->prefs;}
    static FaultRead read_f(void* p) noexcept {return static_cast<Store*>(p)->faults;}
    static ConfigCommit commit_p(void* p,MockConfigRecord const& before,MockConfigRecord const& next) noexcept {
        auto& s=*static_cast<Store*>(p);++s.preference_writes;
        if(s.fail_preferences)return ConfigCommit::unknown;
        if(s.prefs.status!=ConfigReadStatus::record||s.prefs.value!=before)return ConfigCommit::not_committed;
        s.prefs.value=next;return ConfigCommit::committed;
    }
    static ConfigCommit commit_f(void* p,FaultRecord const& before,FaultRecord const& next) noexcept {
        auto& s=*static_cast<Store*>(p);++s.fault_writes;
        if(s.fail_faults)return ConfigCommit::not_committed;
        if(s.faults.status!=ConfigReadStatus::record||s.faults.value!=before)return ConfigCommit::not_committed;
        s.faults.value=next;return ConfigCommit::committed;
    }
    ConfigStoragePort preferences() & noexcept {return {this,read_p,commit_p};}
    FaultStoragePort journal() & noexcept {return {this,read_f,commit_f};}
};
// Test-only root, stable owners, explicit synchronous events. No actuator,
// target runtime, hardware or grant. Preferences and safety config generations
// are separate domains; display preference writes never change safety limits.
class System final {
    ManualClock clock_{};
    Runtime runtime_{clock_.port()};
    MockConfig config_;
    MockFaultJournal journal_;
    MockSensor sensor_{sc};
    MockSafety safety_;
    MockModes modes_{7};
    bool available_{true};
    bool local_stream_available_{true};
    bool journal_clear_{true};
    bool diag_available_{true};
    bool terminal_gate_{};
    MockSafetyDecision last_{};
    MockOutputGate gate_{clock_.port(),{this,read}};
    MockRegulationBoundary regulation_{{{2,1,100,5},sc,7}};
    MockHeater heater_{thermal_id};
    MockFan fan_{thermal_id};
    MockDiagnostics diagnostics_{clock_.port(),44};
    MockLocalUi ui_{12,{this,submit},{this,stop}};
    [[nodiscard]] MockGateIdentity identity() const noexcept {
        auto const gen=modes_.view().generation;
        return {7,gen,sc.epoch,gen};
    }
    [[nodiscard]] MockSafetyInput safety_input() noexcept {
        auto const now=clock_.port().now();
        return {now,sensor_.snapshot(now),7,modes_.view().generation,modes_.view().stop_asserted(),
            good,good,good,good,good,good};
    }
    [[nodiscard]] ModeEvidence evidence() const noexcept {
        return {clock_.port().now(),7,available_&&local_stream_available_&&journal_clear_&&config_.view().has_value()&&
            !terminal_gate_&&runtime_.state()==Lifecycle::running,last_.current==0&&last_.latched==0};
    }
    void refresh() noexcept {
        last_=safety_.evaluate(safety_input());
        (void)modes_.observe(evidence());
        last_=safety_.evaluate(safety_input());
    }
    static std::optional<MockGateContext> read(void const* p) noexcept {
        auto const& s=*static_cast<System const*>(p);
        if(!s.available_)return {};
        // refresh and the borrowed read are serialized in this test root.
        return MockGateContext{s.identity(),s.clock_.port().now(),s.last_,good};
    }
    void log(E e,MockFaultMask mask=0) noexcept {
        if(diag_available_)(void)diagnostics_.record(e,mask);
    }
    static ModeResult submit(void* p,ModeRequest const& r) noexcept {
        auto& s=*static_cast<System*>(p);
        (void)s.inspect();
        auto const result=s.modes_.submit(r,s.evidence());
        (void)s.inspect();
        return result;
    }
    static void stop(void* p) noexcept {
        auto& s=*static_cast<System*>(p);
        s.modes_.stop();
        (void)s.inspect(); // revoke before optional logging; no storage write
        s.log(E::stop_observed);
    }
    [[nodiscard]] MockGateResult reconcile(MockGateResult result) noexcept {
        if(result.reason==R::clock_invalid||result.reason==R::context_regressed){
            terminal_gate_=true;refresh();
        }
        return result;
    }
    bool pair_at(std::uint64_t seq,Tick t) noexcept {
        auto const a=sensor_.submit({SensorRole::chamber,11,sc.epoch,seq,seq,t,Acquisition::valid,17,2},t);
        auto const b=sensor_.submit({SensorRole::element,22,sc.epoch,seq,seq,t,Acquisition::valid,17,2},t);
        return a==SampleStatus::valid&&b==SampleStatus::valid;
    }
public:
    explicit System(Store& storage) noexcept:config_(storage.preferences()),journal_(storage.journal(),domain),
        safety_(safety_config,domain,journal_.restore_for_boot()) {
        (void)config_.reload();
        check(pair_at(1,0),"initial synthetic raw pair");
        check(runtime_.initialize()==Result::ok&&runtime_.prepare()==Result::ok&&runtime_.start()==Result::ok,"actual runtime start");
        (void)inspect();log(E::startup);
    }
    System(System const&)=delete;
    System& operator=(System const&)=delete;
    [[nodiscard]] ModeView mode() const noexcept{return modes_.view();}
    [[nodiscard]] MockSafetyDecision decision() const noexcept{return last_;}
    [[nodiscard]] Lifecycle lifecycle() const noexcept{return runtime_.state();}
    [[nodiscard]] MockGateResult inspect() noexcept{refresh();return reconcile(gate_.observe());}
    [[nodiscard]] MockGateRequest output(std::uint64_t seq) const noexcept{return {identity(),seq,20};}
    [[nodiscard]] MockGateResult request(MockGateRequest const& r) noexcept{refresh();return reconcile(gate_.submit(r));}
    [[nodiscard]] LocalInputEvent event(std::uint64_t seq,MockIntent mode=MockIntent::manual_heat)const noexcept {
        return {12,seq,modes_.view().generation,mode,20,false};
    }
    [[nodiscard]] LocalInputResult input(LocalInputEvent const& e) noexcept {
        auto const result=ui_.input(e);
        // The dedicated STOP callback has already run on first loss. Keep
        // the independent local-source evidence false for this root's life.
        if(result.status==LocalInputStatus::stream_lost&&local_stream_available_){
            local_stream_available_=false;
            (void)inspect();
        }
        return result;
    }
    [[nodiscard]] LocalStopStatus local_stop() noexcept{return ui_.stop();}
    void diagnostic_available(bool value) noexcept{diag_available_=value;}
    void source_available(bool value) noexcept{available_=value;(void)inspect();}
    [[nodiscard]] bool advance() noexcept {
        if(!clock_.advance(1))return false;
        auto const result=runtime_.step();
        (void)inspect();return result==Result::ok;
    }
    [[nodiscard]] bool pair(std::uint64_t seq) noexcept {
        bool const ok=pair_at(seq,*clock_.port().now());(void)inspect();return ok;
    }
    [[nodiscard]] SampleStatus fault(std::uint64_t seq) noexcept {
        auto const t=*clock_.port().now();
        auto const result=sensor_.submit({SensorRole::chamber,11,sc.epoch,seq,seq,t,Acquisition::open_circuit,17,2},t);
        (void)inspect(); // local safety and gate before journal or diagnostics
        return result;
    }
    [[nodiscard]] FaultJournalOutcome persist_fault() noexcept {
        auto const r=journal_.record(last_.latched);
        journal_clear_=r.confirmed.has_value()&&r.pending==0;
        (void)inspect();
        if(last_.latched!=0)log(E::fault_observed,last_.latched);
        if(!journal_clear_)log(E::storage_uncertain);
        return r;
    }
    [[nodiscard]] ConfigOutcome preference(ConfigUpdate const& request) noexcept {
        auto const result=config_.update(request);
        (void)inspect();
        if(!result.confirmed)log(E::storage_uncertain);
        return result;
    }
    [[nodiscard]] ConfigOutcome reload_preferences() noexcept {
        auto const result=config_.reload();(void)inspect();return result;
    }
    [[nodiscard]] std::optional<MockConfigRecord> preferences() const noexcept{return config_.view();}
    [[nodiscard]] NumericBoundaryResult numeric() noexcept {
        auto const denied=inspect();auto const now=clock_.port().now();
        return regulation_.evaluate({now,7,modes_.view(),sensor_.control_snapshot(now),10,
            last_.current==0&&last_.latched==0,denied});
    }
    [[nodiscard]] std::pair<HeaterIntentView,FanIntentView> thermal() noexcept {
        auto const denied=inspect();auto const now=clock_.port().now();
        ThermalMockContext c{now,now,identity(),mode(),last_,denied,good,good};
        ProtectiveCoolingAssessment p{7,sc.epoch,now,CoolingNeed::required_mock,good,good,good};
        return {heater_.evaluate(c),fan_.evaluate(c,p,now)};
    }
    [[nodiscard]] LocalDisplay display() noexcept{return MockLocalUi::project(diagnostics_.snapshot());}
    [[nodiscard]] bool shutdown() noexcept {
        modes_.stop();(void)inspect();
        auto const ok=runtime_.request_stop()==Result::ok&&runtime_.finish_stop()==Result::ok;
        (void)inspect();return ok;
    }
};
static_assert(!std::is_copy_constructible_v<System>);
void denied(MockGateResult result,R reason,char const* label){
    check(result.reason==reason&&result.inhibited()&&!result.applied(),label);
}
}
int main(){
    check(run_foundation_smoke()==0,"actual foundation object linked and invoked");
    Store storage;
    {
        System s(storage);
        check(s.lifecycle()==Lifecycle::running&&s.mode().ready&&s.mode().stop_asserted(),"clean mock boot stopped");
        check(s.decision().latched==0,"clean restore with current pair");
        denied(s.inspect(),R::stop_asserted,"boot gate denied");
        check(s.persist_fault().status==J::unchanged&&storage.fault_writes==0,"clean fault journal no write");
        check(s.display().latest&&s.display().latest->signal==E::startup&&s.display().rejected==0,"clean journal does not fabricate fault event");
        auto result=s.input(s.event(1,MockIntent::local_auto));
        check(result.mode_result==M::admitted_mock,"actual local UI -> modes");
        auto const old=s.output(1);
        denied(s.request(old),R::no_permit,"no physical grant");
        auto const n=s.numeric();
        check(n.status==NumericBoundaryStatus::inhibited&&n.numeric.bounded_coordinate==0,"actual numeric boundary");
        auto const therm=s.thermal();
        check(therm.first.disposition==D::recorded_denied&&therm.second.protective==P::recorded_denied&&
            !therm.first.applied()&&!therm.second.applied(),"actual thermal observers");
        check(s.preference({1,{true,2},true}).status==C::committed,"preference transaction");
        check(s.mode().intent==MockIntent::local_auto,"display preference not safety config");
        storage.fail_preferences=true;
        check(s.preference({2,{true,3},true}).status==C::uncertain,"uncertain preference");
        check(s.mode().stop_asserted()&&!s.mode().ready,"uncertainty revokes intent");
        denied(s.request(old),R::stop_asserted,"old output during uncertainty");
        auto const writes=storage.preference_writes;
        s.diagnostic_available(false);
        check(s.local_stop()==LocalStopStatus::delivered_mock,"STOP with uncertain storage and no log");
        check(storage.preference_writes==writes&&storage.fault_writes==0,"STOP no persistence prerequisite");
        storage.fail_preferences=false;
        check(s.reload_preferences().status==C::loaded&&s.mode().ready&&s.mode().stop_asserted(),"reload not rearm");
        check(s.input(s.event(2)).mode_result==M::admitted_mock,"explicit fresh input");
        auto pending=s.event(3);
        s.source_available(false);
        denied(s.inspect(),R::context_unavailable,"gate context outage");
        check(s.mode().stop_asserted(),"context outage revokes");
        s.source_available(true);
        check(s.input(pending).mode_result==M::stale_generation,"old UI event after outage");
        check(s.input(s.event(4)).mode_result==M::admitted_mock,"new intent after outage");
        check(s.advance(),"runtime step");
        storage.fail_faults=true;
        check(s.fault(2)==SampleStatus::open_circuit,"raw fault");
        check((s.decision().latched&open)!=0&&s.mode().stop_asserted()&&storage.fault_writes==0,"fault inhibits before journal");
        denied(s.inspect(),R::stop_asserted,"fault gate remains denied");
        auto failed=s.persist_fault();
        check(failed.status==J::not_committed&&(failed.pending&open)!=0,"pending fault on write failure");
        check(s.advance()&&s.pair(3),"raw recovery");
        check((s.decision().latched&open)!=0&&!s.mode().ready,"recovery cannot clear latch");
        check(s.input(s.event(5)).mode_result==M::unavailable,"fault blocks intent");
        storage.fail_faults=false;s.diagnostic_available(true);
        check(s.persist_fault().status==J::committed,"explicit retry confirms fault");
        check(storage.faults.value&&(storage.faults.value->reasons&open)!=0,"stored reason");
        auto const display=s.display();
        check(display.latest&&display.latest->signal==E::fault_observed&&!display.heater_applied()&&!display.fan_rotation(),"historical fault UI no physical inference");
        check(s.shutdown()&&s.lifecycle()==Lifecycle::stopped,"actual runtime shutdown");
        check(s.input(s.event(6)).mode_result==M::unavailable,"shutdown blocks intent");
    }
    System reboot(storage);
    check(reboot.preferences()&&reboot.preferences()->generation==2,"confirmed preference restored");
    check((reboot.decision().latched&open)!=0&&reboot.mode().stop_asserted()&&!reboot.mode().ready,"fault restored without auto start");
    check(reboot.input(reboot.event(1)).mode_result==M::unavailable,"restored latch blocks");
    denied(reboot.inspect(),R::stop_asserted,"reboot gate inhibited");
    Store damaged;
    damaged.faults={ConfigReadStatus::corrupt,{}};
    System invalid_boot(damaged);
    check((invalid_boot.decision().latched&fault_bit(MockFault::restore))!=0&&
        invalid_boot.mode().stop_asserted()&&!invalid_boot.mode().ready,"corrupt journal inhibits full boot");
    check(invalid_boot.input(invalid_boot.event(1)).mode_result==M::unavailable,"corrupt journal blocks local intent");
    denied(invalid_boot.inspect(),R::stop_asserted,"corrupt boot gate denied");
    check(damaged.fault_writes==0&&damaged.preference_writes==0,"corrupt boot no destructive write");
    Store absent;
    absent.prefs={ConfigReadStatus::absent,{}};
    System missing_preferences(absent);
    check(!missing_preferences.preferences()&&!missing_preferences.mode().ready&&
        missing_preferences.mode().stop_asserted(),"absent preferences not defaulted");
    check(missing_preferences.local_stop()==LocalStopStatus::delivered_mock,"STOP on missing preference boot");
    check(absent.preference_writes==0&&absent.fault_writes==0,"absent boot no implicit provisioning");
    // Integrated local stream loss: STOP is independent of storage and
    // diagnostic availability, and a late input cannot repair a lost stream.
    for(unsigned scenario=0;scenario<2;++scenario){
        Store local_storage;
        System s(local_storage);
        check(s.input(s.event(1)).mode_result==M::admitted_mock,"loss scenario initial local intent");
        auto const before=s.output(1);
        auto const generation=s.mode().generation;
        local_storage.fail_preferences=true;local_storage.fail_faults=true;
        s.diagnostic_available(scenario==0);
        auto lost=s.event(3);
        if(scenario==1){
            lost.loss=true;lost.session=0;lost.sequence=0;lost.authority=0;
        }
        auto const result=s.input(lost);
        check(result.status==LocalInputStatus::stream_lost&&
              result.loss_stop==LocalStopStatus::delivered_mock&&!result.mode_result,
              "loss invokes dedicated STOP without forwarding");
        check(s.mode().stop_asserted()&&!s.mode().ready&&s.mode().generation!=generation,
              "loss revokes old authority and local readiness");
        denied(s.request(before),R::stop_asserted,"loss denies old output");
        check(local_storage.preference_writes==0&&local_storage.fault_writes==0,
              "loss STOP has no storage prerequisite");
        auto const late=s.input(s.event(2));
        check(late.status==LocalInputStatus::stream_lost&&!late.mode_result,
              "late missing event cannot heal lost stream");
        auto const fresh=s.input(s.event(4));
        check(fresh.status==LocalInputStatus::stream_lost&&!fresh.mode_result&&s.mode().stop_asserted(),
              "fresh authority cannot heal lost stream");
        auto const history=s.display();
        check(history.latest&&history.latest->signal==(scenario==0?E::stop_observed:E::startup),
              "optional diagnostic history cannot affect STOP");
        check(s.local_stop()==LocalStopStatus::delivered_mock,"dedicated STOP remains callable after loss");
        check(s.advance()&&s.mode().stop_asserted()&&!s.mode().ready,"runtime step cannot restore intent or readiness");
        s.source_available(false);
        s.source_available(true);
        check(s.mode().stop_asserted()&&!s.mode().ready,"context recovery cannot repair local stream");
        local_storage.fail_preferences=false;local_storage.fail_faults=false;
        check(s.reload_preferences().status==C::loaded&&!s.mode().ready,
              "storage recovery cannot repair local stream");
        check(s.input(s.event(5)).status==LocalInputStatus::stream_lost&&
              s.mode().stop_asserted()&&!s.mode().ready,"later input remains unavailable");
        check(s.shutdown()&&s.lifecycle()==Lifecycle::stopped,"loss does not prevent shutdown");
        check(local_storage.preference_writes==0&&local_storage.fault_writes==0,
              "shutdown after loss needs no implicit writes");
    }
    // New synthetic root: not a durable session identity or replay proof.
    Store fresh_storage;
    System fresh_root(fresh_storage);
    check(fresh_root.mode().stop_asserted()&&fresh_root.mode().ready,"new root starts stopped with available stream");
    check(fresh_root.input(fresh_root.event(1)).mode_result==M::admitted_mock,
          "new synthetic root needs explicit input");
    std::printf("THERMION_FULL_HOST_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
