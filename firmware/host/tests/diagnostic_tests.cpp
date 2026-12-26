#include "thm/mock_diagnostics.hpp"
#include "thm/manual_clock.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_sensor.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
using S=DiagnosticStatus;
using E=DiagnosticSignal;
constexpr auto open=fault_bit(MockFault::sensor_open);
struct Adjustable {
    Tick value{};
    static Tick read(void const* p) noexcept {return static_cast<Adjustable const*>(p)->value;}
};
}
static_assert(!std::is_copy_constructible_v<MockDiagnostics>);
static_assert(std::is_trivially_copyable_v<DiagnosticSnapshot>);
int main() {
    ManualClock clock;MockDiagnostics d(clock.port(),7);
    auto view=d.snapshot();
    check(view.count==0&&view.session==7&&view.evaluated_at==0&&!view.terminal,"empty known snapshot");
    check(d.record(E::startup)==S::recorded,"startup recorded");
    check(d.record(E::fault_observed,open)==S::recorded,"typed fault");
    check(d.record(E::fault_observed)==S::invalid_event,"zero reason invalid");
    check(d.record(E::fault_observed,1U<<31)==S::invalid_event,"unknown bit invalid");
    check(d.record(E::startup,open)==S::invalid_event,"untyped payload rejected");
    check(d.record(static_cast<E>(99))==S::invalid_event,"unknown signal rejected");
    check(clock.advance(1),"advance");
    view=d.snapshot();
    check(view.count==2&&view.rejected==4&&view.evicted==0,"loss classes distinct");
    check(view.entries[0].event.sequence==1&&view.entries[1].event.sequence==2,"no sequence consumed by rejection");
    check(view.entries[0].age==1&&view.entries[1].age==1,"age in logical ticks");
    view.entries[0].event.reasons=open;
    check(d.snapshot().entries[0].event.reasons==0,"snapshot copy");
    for(unsigned k=0;k<20;++k) {
        check(clock.advance(1),"tick");
        check(d.record(E::gate_denied)==S::recorded,"bounded overwrite");
    }
    view=d.snapshot();
    check(view.count==diagnostic_capacity&&view.evicted==14&&view.rejected==4,"ring loss exact");
    for(std::size_t i=0;i<view.count;++i) {
        check(view.entries[i].event.sequence==15+i,"oldest first after wrap");
        check(view.entries[i].age==7-i&&view.entries[i].event.session==7,"age and session after wrap");
    }
    MockDiagnostics missing({},9);
    check(missing.record(E::stop_observed)==S::unavailable,"missing clock");
    view=missing.snapshot();
    check(!view.evaluated_at&&view.count==0&&view.rejected==1&&!view.terminal,"unknown time explicit");
    MockDiagnostics invalid(clock.port(),0);
    check(invalid.record(E::startup)==S::terminal&&invalid.snapshot().terminal,"invalid session");
    Adjustable a{10};MockDiagnostics backwards({&a,Adjustable::read},8);
    check(backwards.record(E::startup)==S::recorded,"rollback setup");
    a.value=9;
    view=backwards.snapshot();
    check(view.terminal&&!view.evaluated_at&&!view.entries[0].age,"rollback removes age validity");
    a.value=11;
    check(backwards.record(E::startup)==S::terminal,"rollback terminal");
    check(backwards.snapshot().count==1&&backwards.snapshot().rejected==1,"terminal retains prior record");
    Adjustable max{std::numeric_limits<Tick>::max()-1};
    MockDiagnostics edge({&max,Adjustable::read},11);
    check(edge.record(E::startup)==S::recorded,"max baseline");
    ++max.value;
    check(edge.snapshot().entries[0].age==1,"max tick age");
    max.value=0;
    check(edge.record(E::startup)==S::terminal,"tick wrap rejected");

    // Actual local safety observer remains independent of diagnostic loss.
    constexpr MockSensorConfig sc{11,22,{1,2,3},10,2};
    MockSensor sensor(sc);
    MockSafety safety({sc,7,100,200});
    constexpr auto good=MockEvidence::satisfied;
    auto const x=MockObservation{SensorRole::chamber,11,sc.epoch,1,1,0,Acquisition::open_circuit,17,2};
    auto const y=MockObservation{SensorRole::element,22,sc.epoch,1,1,0,Acquisition::valid,17,2};
    check(sensor.submit(x,0)==SampleStatus::open_circuit&&sensor.submit(y,0)==SampleStatus::valid,"actual raw fault");
    MockSafetyInput in{0,sensor.snapshot(0),7,1,true,good,good,good,good,good,good};
    auto const decision=safety.evaluate(in);
    check((decision.latched&open)!=0&&decision.inhibited(),"actual safety latch");
    check(d.record(E::fault_observed,decision.latched)==S::recorded,"passive fault projection");
    for(unsigned k=0;k<diagnostic_capacity;++k)
        check(d.record(E::gate_denied)==S::recorded,"evict diagnostic fault");
    check(d.snapshot().entries[0].event.signal==E::gate_denied,"fault log evicted");
    check(safety.evaluate(in).latched==decision.latched,"logging cannot clear latch");
    check(missing.record(E::fault_observed,decision.latched)==S::unavailable,"diagnostic failure");
    check(safety.evaluate(in).latched==decision.latched,"diagnostic failure cannot clear latch");
    // A reader must distinguish its own missing interval from the total
    // lifetime evictions. A cursor cannot silently cross a session boundary.
    ManualClock cursor_clock;MockDiagnostics stream(cursor_clock.port(),33);
    using R=DiagnosticReadStatus;
    auto page=stream.snapshot(DiagnosticCursor{33,0});
    check(page.status==R::incremental&&page.count==0&&page.latest_sequence==0,"empty incremental read");
    check(stream.snapshot(DiagnosticCursor{34,0}).status==R::invalid_cursor,"wrong session empty");
    for(unsigned k=0;k<12;++k) {
        check(cursor_clock.advance(1),"cursor tick");
        check(stream.record(E::stop_observed)==S::recorded,"cursor fixture record");
    }
    page=stream.snapshot();
    check(page.status==R::full&&page.retained_count==8&&page.count==8&&page.latest_sequence==12,"full history metadata");
    page=stream.snapshot(DiagnosticCursor{33,2});
    check(page.status==R::gap&&page.missing_after_cursor==2&&page.evicted==4&&page.count==8,"exact reader gap");
    check(page.entries[0].event.sequence==5&&page.entries[0].event.captured_at==5&&page.entries[0].age==7,"capture provenance");
    page=stream.snapshot(DiagnosticCursor{33,4});
    check(page.status==R::incremental&&page.missing_after_cursor==0&&page.count==8,"cursor at retained boundary");
    page=stream.snapshot(DiagnosticCursor{33,10});
    check(page.status==R::incremental&&page.retained_count==8&&page.count==2&&
        page.entries[0].event.sequence==11&&page.entries[1].event.sequence==12,"incremental suffix");
    page=stream.snapshot(DiagnosticCursor{33,12});
    check(page.status==R::incremental&&page.count==0&&page.retained_count==8,"up-to-date cursor");
    for(auto invalid_cursor:{DiagnosticCursor{34,0},DiagnosticCursor{33,13},DiagnosticCursor{0,0}}) {
        page=stream.snapshot(invalid_cursor);
        check(page.status==R::invalid_cursor&&page.count==0&&page.retained_count==8&&page.latest_sequence==12,"invalid cursor no events");
    }
    check(stream.snapshot().rejected==0&&stream.snapshot().evicted==4,"reader does not change capture counters");
    page=backwards.snapshot(DiagnosticCursor{8,0});
    check(page.status==R::incremental&&page.terminal&&page.count==1&&!page.entries[0].age,"terminal historical read without fabricated age");
    // Independent expected sequence arithmetic across empty, filling and
    // repeatedly wrapped rings. Include rejected records between successes.
    for(std::size_t n=0;n<=3*diagnostic_capacity;++n){
        ManualClock ticks;MockDiagnostics history(ticks.port(),55);
        for(std::size_t i=0;i<n;++i){
            check(ticks.advance(1),"matrix tick");
            check(history.record(E::startup,open)==S::invalid_event,"matrix rejected");
            check(history.record(E::stop_observed)==S::recorded,"matrix recorded");
        }
        auto const retained=n<diagnostic_capacity?n:diagnostic_capacity;
        auto const evictions=n-retained;
        for(std::size_t after=0;after<=n+1;++after){
            auto const snapshot=history.snapshot(DiagnosticCursor{55,after});
            bool const invalid=after>n;
            auto const gap=!invalid&&after<evictions?evictions-after:0U;
            auto const start=after>evictions?after:evictions;
            auto const expected=invalid?0U:n-start;
            check(snapshot.status==(invalid?R::invalid_cursor:gap?R::gap:R::incremental)&&
                snapshot.count==expected&&snapshot.retained_count==retained&&
                snapshot.missing_after_cursor==gap&&snapshot.latest_sequence==n,
                "matrix cursor disposition");
            check(snapshot.session==55&&snapshot.evicted==evictions&&snapshot.rejected==n&&
                snapshot.evaluated_at==n&&!snapshot.terminal&&!snapshot.counters_saturated,
                "matrix counters and time");
            for(std::size_t i=0;i<diagnostic_capacity;++i){
                auto const& entry=snapshot.entries[i];
                if(i<expected){
                    auto const seq=start+i+1;
                    check(entry.event==DiagnosticEvent{55,seq,seq,E::stop_observed,0}&&
                        entry.age==n-seq,"matrix exact suffix");
                }else check(entry.event==DiagnosticEvent{}&&!entry.age,"matrix unused entry cleared");
            }
        }
    }
    // Rollback preserves the suffix and makes capture ages explicitly unknown.
    Adjustable clock2{10};MockDiagnostics old({&clock2,Adjustable::read},62);
    for(std::size_t i=0;i<diagnostic_capacity+2;++i){
        check(old.record(E::startup)==S::recorded,"rollback suffix record");
    }
    clock2.value=9;
    auto const stale=old.snapshot(DiagnosticCursor{62,diagnostic_capacity});
    check(stale.terminal&&!stale.evaluated_at&&stale.count==2&&stale.status==R::incremental,
        "rollback suffix retained");
    check(stale.entries[0].event.sequence==diagnostic_capacity+1&&
        stale.entries[1].event.sequence==diagnostic_capacity+2&&
        !stale.entries[0].age&&!stale.entries[1].age,"rollback suffix ages absent");
    // Mixed typed events, equal capture ticks, rejected records and wrap:
    // the cursor boundary must derive from successful captures only.
    ManualClock mixed_clock;MockDiagnostics mixed(mixed_clock.port(),73);
    constexpr std::array signals{E::startup,E::fault_observed,E::stop_observed,
                                 E::gate_denied,E::storage_uncertain};
    constexpr auto total=3*diagnostic_capacity+1;
    for(std::size_t i=0;i<total;++i){
        check(mixed.record(E::fault_observed)==S::invalid_event,"mixed invalid capture");
        if(i%2==0)check(mixed_clock.advance(1),"mixed tick");
        auto const signal=signals[i%signals.size()];
        check(mixed.record(signal,signal==E::fault_observed?open:0)==S::recorded,
              "mixed valid capture");
    }
    constexpr auto lost=total-diagnostic_capacity;
    for(std::size_t after=0;after<=total+1;++after){
        auto const q=mixed.snapshot(DiagnosticCursor{73,after});
        bool const invalid=after>total;
        auto const start=after>lost?after:lost;
        auto const expected=invalid?0U:total-start;
        check(q.status==(invalid?R::invalid_cursor:after<lost?R::gap:R::incremental)&&
              q.count==expected&&q.retained_count==diagnostic_capacity&&
              q.latest_sequence==total&&q.evicted==lost&&q.rejected==total&&
              q.missing_after_cursor==(!invalid&&after<lost?lost-after:0U),
              "mixed cursor boundary");
        for(std::size_t i=0;i<diagnostic_capacity;++i){
            auto const& entry=q.entries[i];
            if(i<expected){
                auto const n=start+i;
                auto const signal=signals[n%signals.size()];
                auto const tick=n/2+1;
                check(entry.event==DiagnosticEvent{73,n+1,tick,signal,
                      signal==E::fault_observed?open:0}&&entry.age==(total+1)/2-tick,
                      "mixed exact event and age");
            }else check(entry.event==DiagnosticEvent{}&&!entry.age,"mixed unused entry");
        }
    }
    std::printf("THERMION_DIAGNOSTIC_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
