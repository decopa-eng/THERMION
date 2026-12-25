#include "thm/foundation.hpp"
#include "thm/manual_clock.hpp"
#include "thm/runtime.hpp"
#include "thm/mock_board.hpp"
#include "thm/mock_hal.hpp"
#include "thm/mock_unavailable_storage.hpp"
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
using namespace thm;
namespace {
struct Root {
    MockModes& modes;
    static void stop(void* p) noexcept {static_cast<Root*>(p)->modes.stop();}
};
}
int unavailable_composition() noexcept {
    unsigned n{},failed{};
    auto check=[&](bool condition,char const* label) {
        ++n;if(!condition){++failed;std::fprintf(stderr,"FAIL %s\n",label);}
    };
    check(run_foundation_smoke()==0,"foundation witness");
    ManualClock clock;
    Runtime runtime(clock.port());
    MockBoard board;
    MockHal hal(board);
    MockUnavailableStorage storage;
    auto const bv=board.observe();
    check(bv.disposition==BoardDisposition::unqualified&&!bv.qualified_revision&&!bv.resources_admitted,"unqualified board");
    check(!hal.raw(SensorRole::chamber)&&!hal.raw(SensorRole::element),"no fabricated sensor values");
    check(!hal.local_input()&&!hal.input_available()&&!hal.indicator_available(),"no local hardware claims");
    check(hal.feedback()==MockEvidence::unknown,"unknown feedback");
    MockConfig config(storage.config());
    MockFaultJournal journal(storage.faults(),42);
    check(config.reload().status==ConfigStatus::unavailable&&!config.view(),"no default preferences");
    auto const boot=journal.restore_for_boot();
    check(!boot.record&&boot.unresolved,"no clean fault record");
    check(journal.record(fault_bit(MockFault::restore)).status==FaultJournalStatus::unavailable,"no persistence claim");
    check(config.update({1,{true,2},true}).status==ConfigStatus::unavailable,"no write claim");
    auto cp=storage.config();auto fp=storage.faults();
    check(cp.valid()&&fp.valid(),"explicit unavailable ports");
    check(cp.commit(cp.context,{}, {})==ConfigCommit::not_committed &&
          fp.commit(fp.context,{}, {})==ConfigCommit::not_committed,"direct transaction cannot commit");
    constexpr MockSensorConfig sc{11,22,{1,2,3},10,2};
    MockSensor sensor(sc);
    MockSafety safety({sc,7,100,200},42,boot);
    MockModes modes(7);
    auto const now=clock.port().now();
    auto const raw=sensor.snapshot(now);
    auto const decision=safety.evaluate({now,raw,7,modes.view().generation,true,
        MockEvidence::unknown,hal.feedback(),MockEvidence::unknown,
        MockEvidence::unknown,MockEvidence::unknown,MockEvidence::unknown});
    check(decision.inhibited()&&(decision.latched&fault_bit(MockFault::restore))!=0,"restore inhibits");
    auto const evidence=ModeEvidence{now,7,hal.input_available()&&config.view().has_value(),false};
    (void)modes.observe(evidence);
    check(modes.view().stop_asserted()&&!modes.view().ready,"no mode admission");
    check(modes.submit({MockIntent::manual_heat,MockSource::local,modes.view().generation,1,20},evidence)==ModeResult::unavailable,"unavailable intent");
    MockOutputGate gate(clock.port(),{});
    auto const denied=gate.observe();
    check(denied.inhibited()&&!denied.applied()&&denied.reason==MockGateReason::context_unavailable,"gate unavailable");
    MockRegulationBoundary regulation({{2,1,100,5},sc,7});
    auto const numeric=regulation.evaluate({now,7,modes.view(),sensor.control_snapshot(now),10,false,denied});
    check(numeric.numeric.bounded_coordinate==0&&numeric.numeric.integral==0,"numeric zero");
    MockHeater heater({7,sc.epoch});MockFan fan({7,sc.epoch});
    auto const gen=modes.view().generation;
    ThermalMockContext ctx{now,now,{7,gen,sc.epoch,gen},modes.view(),decision,denied,hal.feedback(),MockEvidence::unknown};
    auto const h=heater.evaluate(ctx);auto const f=fan.evaluate(ctx,{},now);
    check(!h.applied()&&!f.applied()&&!f.observed_rotation()&&!f.observed_airflow()&&
        f.observed_need==CoolingNeed::unknown,"no output/feedback inference");
    MockDiagnostics diagnostics(clock.port(),44);
    check(diagnostics.record(DiagnosticSignal::fault_observed,decision.latched)==DiagnosticStatus::recorded,"passive fault log");
    Root root{modes};MockLocalUi ui(12,{}, {&root,Root::stop});
    check(ui.stop()==LocalStopStatus::delivered_mock&&modes.view().stop_asserted(),"synthetic STOP callback");
    auto const display=MockLocalUi::project(diagnostics.snapshot());
    check(display.latest&&display.latest->reasons==decision.latched&&!display.heater_applied()&&!display.fan_rotation(),"historical log only");
    check(runtime.initialize()==Result::ok&&runtime.prepare()==Result::ok&&runtime.start()==Result::ok,"logical runtime only");
    check(runtime.request_stop()==Result::ok&&runtime.finish_stop()==Result::ok&&runtime.state()==Lifecycle::stopped,"logical shutdown");
    std::printf("THERMION_TARGET_MOCK_CHECKS %u/%u\n",n-failed,n);
    return failed?1:0;
}
