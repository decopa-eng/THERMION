#include "thm/mock_local_ui.hpp"
#include "thm/mock_modes.hpp"
#include "thm/mock_diagnostics.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
using I=LocalInputStatus;
using D=LocalDisplayStatus;
using M=ModeResult;
using E=DiagnosticSignal;
using S=LocalStopStatus;
[[nodiscard]] bool empty_display(LocalDisplay const& d) noexcept {
    return d.status==D::unavailable&&!d.session&&d.retained==0&&d.evicted==0&&d.rejected==0&&
        !d.loss_known&&!d.counters_saturated&&!d.latest&&!d.capture_age&&!d.snapshot_evaluated_at&&
        !d.heater_applied()&&!d.fan_rotation();
}
struct Root {
    ManualClock clock;
    MockModes modes{7};
    MockDiagnostics diagnostics{clock.port(),44};
    unsigned submitted{},stopped{};
    bool ready{true};
    ModeEvidence evidence() const noexcept {return {clock.port().now(),7,true,ready};}
    Root(){(void)modes.observe(evidence());}
    static ModeResult submit(void* p,ModeRequest const& request) noexcept {
        auto& self=*static_cast<Root*>(p);
        ++self.submitted;
        return self.modes.submit(request,self.evidence());
    }
    static void stop(void* p) noexcept {
        auto& self=*static_cast<Root*>(p);++self.stopped;self.modes.stop();
    }
    LocalInputEvent event(std::uint64_t seq,MockIntent intent=MockIntent::manual_heat) const noexcept {
        return {12,seq,modes.view().generation,intent,20,false};
    }
};
}
static_assert(!std::is_copy_constructible_v<MockLocalUi>);
int main() {
    Root r;MockLocalUi ui(12,{&r,Root::submit},{&r,Root::stop});
    auto first=r.event(1);
    auto result=ui.input(first);
    check(result.status==I::forwarded&&result.mode_result==M::admitted_mock,"actual local intent owner");
    check(r.modes.view().intent==MockIntent::manual_heat,"synthetic intent selected");
    check(ui.input(first).status==I::replay&&r.submitted==1,"duplicate does not forward");
    auto pending=r.event(2);
    check(ui.stop()==S::delivered_mock&&r.modes.view().stop_asserted()&&r.stopped==1,"dedicated STOP");
    result=ui.input(pending);
    check(result.status==I::forwarded&&result.mode_result==M::stale_generation,"old queued intent retired by actual mode owner");
    check(r.modes.view().stop_asserted(),"no restart");
    check(ui.input(r.event(3,MockIntent::user_fan)).mode_result==M::admitted_mock,"fresh user intent");
    check(ui.input(r.event(5)).status==I::stream_lost,"sequence gap stops");
    check(r.modes.view().stop_asserted()&&r.stopped==2,"loss STOP");
    check(ui.input(r.event(6)).status==I::stream_lost,"no implicit loss recovery");
    check(ui.stop()==S::delivered_mock&&r.stopped==3,"STOP remains accessible after loss");
    Root invalid;MockLocalUi input(12,{&invalid,Root::submit},{&invalid,Root::stop});
    auto e=invalid.event(1);e.session=13;
    check(input.input(e).status==I::invalid,"wrong input session");
    e=invalid.event(0);check(input.input(e).status==I::invalid,"zero sequence");
    e=invalid.event(1);e.authority=0;
    check(input.input(e).status==I::invalid,"zero authority");
    check(input.input(invalid.event(1)).status==I::replay,"invalid consumed sequence");
    check(input.input(invalid.event(2,MockIntent::stopped)).status==I::invalid,"STOP not ordinary intent");
    check(input.input(invalid.event(3,static_cast<MockIntent>(99))).status==I::invalid,"unknown intent");
    check(invalid.submitted==0,"invalid events never forward");
    e=invalid.event(4);e.expires_at=0;
    check(input.input(e).mode_result==M::expired,"actual owner validates expiry");
    check(input.input(invalid.event(5)).mode_result==M::admitted_mock,"valid next event");
    e=invalid.event(5);e.loss=true;
    check(input.input(e).status==I::stream_lost&&invalid.modes.view().stop_asserted(),"explicit loss even duplicate");
    Root ports;
    MockLocalUi no_intent(12,{}, {&ports,Root::stop});
    check(no_intent.input(ports.event(1)).status==I::unavailable,"intent port missing");
    check(no_intent.stop()==S::delivered_mock,"STOP independent of intent port");
    MockLocalUi no_stop(12,{&ports,Root::submit},{});
    check(no_stop.input(ports.event(1)).status==I::unavailable&&ports.submitted==0,"no intent without STOP route");
    check(no_stop.stop()==S::unavailable,"no false STOP delivery");
    MockLocalUi bad_session(0,{&ports,Root::submit},{&ports,Root::stop});
    check(bad_session.input(ports.event(1)).status==I::stream_lost,"invalid input stream");
    check(bad_session.stop()==S::delivered_mock,"STOP independent of input session");

    auto display=MockLocalUi::project(r.diagnostics.snapshot());
    check(display.status==D::timed_history&&display.retained==0&&!display.latest&&display.loss_known,"known empty capture");
    constexpr auto open=fault_bit(MockFault::sensor_open);
    check(r.diagnostics.record(E::fault_observed,open)==DiagnosticStatus::recorded,"actual diagnostic record");
    check(r.clock.advance(1),"capture tick");
    display=MockLocalUi::project(r.diagnostics.snapshot());
    check(display.latest&&display.latest->reasons==open&&display.capture_age==1,"historical fault event with capture age");
    check(!display.heater_applied()&&!display.fan_rotation(),"no physical inference");
    for(unsigned k=0;k<10;++k)
        check(r.diagnostics.record(E::gate_denied)==DiagnosticStatus::recorded,"bounded log");
    auto snapshot=r.diagnostics.snapshot();
    display=MockLocalUi::project(snapshot);
    check(display.retained==8&&display.evicted==3&&display.latest->signal==E::gate_denied,"loss visible, no current fault inference");
    for(unsigned k=0;k<12;++k) {
        auto bad=snapshot;
        switch(k) {
        case 0:bad.count=diagnostic_capacity+1;break;
        case 1:bad.retained_count=0;break;
        case 2:bad.session=0;break;
        case 3:bad.latest_sequence=0;break;
        case 4:bad.entries[0].event.sequence=0;break;
        case 5:bad.entries[0].event.session=99;break;
        case 6:bad.entries[0].age=99;break;
        case 7:bad.entries[0].event.captured_at=99;break;
        case 8:bad.entries[0].event.reasons=open;break;
        case 9:bad.entries[0].event.signal=static_cast<E>(99);break;
        case 10:bad.evicted=0;break;
        case 11:bad.terminal=true;break;
        }
        display=MockLocalUi::project(bad);
        check(empty_display(display),"invalid projection clears every field");
    }
    check(MockLocalUi::project(r.diagnostics.snapshot(DiagnosticCursor{44,5})).status==D::unavailable,"partial page not full status");
    MockDiagnostics missing({},55);
    display=MockLocalUi::project(missing.snapshot());
    check(display.status==D::historical&&!display.capture_age&&!display.latest,"unknown time not fresh");
    check(ui.stop()==S::delivered_mock,"STOP independent of display failure");
    Root loss;MockLocalUi loss_ui(12,{&loss,Root::submit},{&loss,Root::stop});
    check(loss_ui.input(loss.event(1)).mode_result==M::admitted_mock,"loss setup");
    auto corrupt=loss.event(0);corrupt.session=99;corrupt.loss=true;
    auto lost=loss_ui.input(corrupt);
    check(lost.status==I::stream_lost&&lost.loss_stop==S::delivered_mock&&
        loss.modes.view().stop_asserted(),"explicit fixture loss despite malformed metadata");
    check(loss_ui.input(loss.event(2)).status==I::stream_lost,"loss remains terminal");
    auto lost_again=loss_ui.notify_loss();
    check(lost_again.loss_stop==S::delivered_mock&&loss.stopped==2,"explicit repeated loss STOP");
    Root unavailable;MockLocalUi missing_stop(12,{&unavailable,Root::submit},{});
    lost=missing_stop.input(unavailable.event(2));
    check(lost.status==I::stream_lost&&lost.loss_stop==S::unavailable,"gap reports failed STOP route");
    check(missing_stop.input(unavailable.event(3)).status==I::stream_lost&&unavailable.submitted==0,"no forwarding after failed STOP route");
    auto impossible=snapshot;impossible.counters_saturated=true;impossible.evicted=0;
    check(MockLocalUi::project(impossible).status==D::unavailable,"saturated counters cannot hide invalid evictions");
    impossible=snapshot;impossible.count=7;impossible.retained_count=7;impossible.evicted=4;
    for(std::size_t i=0;i<7;++i)impossible.entries[i]=snapshot.entries[i+1];
    check(MockLocalUi::project(impossible).status==D::unavailable,"full history cannot silently omit retained event");
    auto saved=r.diagnostics.snapshot();
    check(r.clock.advance(5),"consumer advances");
    display=MockLocalUi::project(saved);
    check(display.status==D::timed_history&&display.snapshot_evaluated_at==saved.evaluated_at&&
        display.capture_age==saved.entries[saved.count-1].age,"cached history never claims current consumer time");
    // Corrupt the final retained event after every earlier event validates.
    // No metadata from an otherwise valid prefix may leak into the display.
    for(unsigned k=0;k<6;++k){
        auto bad=saved;
        auto& last=bad.entries[bad.count-1];
        switch(k){
        case 0:last.event.sequence=0;break;
        case 1:last.event.session=0;break;
        case 2:last.age.reset();break;
        case 3:last.event.signal=static_cast<E>(255);break;
        case 4:last.event.reasons=open;break;
        case 5:last.event.captured_at=0;break;
        }
        check(empty_display(MockLocalUi::project(bad)),"late corruption returns entirely empty display");
    }
    auto historical=saved;
    historical.evaluated_at.reset();
    for(std::size_t i=0;i<historical.count;++i)historical.entries[i].age.reset();
    display=MockLocalUi::project(historical);
    check(display.status==D::historical&&display.session==historical.session&&
        display.latest==historical.entries[historical.count-1].event&&
        !display.capture_age&&!display.snapshot_evaluated_at&&display.retained==historical.count&&
        display.evicted==historical.evicted&&display.rejected==historical.rejected&&display.loss_known,
        "nonempty untimed history retains exact metadata");
    historical.entries[historical.count-1].age=0;
    check(empty_display(MockLocalUi::project(historical)),"age without evaluation rejected");
    auto saturated=saved;saturated.counters_saturated=true;
    display=MockLocalUi::project(saturated);
    check(display.status==D::timed_history&&display.counters_saturated&&display.session==saved.session&&
        display.retained==saved.count&&display.evicted==saved.evicted&&display.rejected==saved.rejected&&
        display.latest==saved.entries[saved.count-1].event&&
        display.capture_age==saved.entries[saved.count-1].age&&display.snapshot_evaluated_at==saved.evaluated_at,
        "valid saturated counters retain exact projection");
    // Exercise both conditional aggregate branches with a full independent
    // inventory of empty, one-entry and saturated ring projections.
    for(bool timed:{false,true}){
        for(std::size_t count=0;count<=diagnostic_capacity;++count){
            DiagnosticSnapshot candidate{};
            candidate.session=91;candidate.count=count;candidate.retained_count=count;
            candidate.latest_sequence=count;candidate.rejected=7;
            if(timed)candidate.evaluated_at=100;
            for(std::size_t i=0;i<count;++i){
                candidate.entries[i].event={91,i+1,static_cast<Tick>(i),E::startup,0};
                if(timed)candidate.entries[i].age=100-i;
            }
            // Unused storage is not a retained event.
            if(count<diagnostic_capacity)candidate.entries[count].event.session=999;
            auto const result=MockLocalUi::project(candidate);
            check(result.status==(timed?D::timed_history:D::historical)&&
                result.session==91&&result.retained==count&&result.evicted==0&&
                result.rejected==7&&result.loss_known&&!result.counters_saturated&&
                result.snapshot_evaluated_at==candidate.evaluated_at,"aggregate metadata");
            check(count?(result.latest==candidate.entries[count-1].event&&
                result.capture_age==candidate.entries[count-1].age):
                (!result.latest&&!result.capture_age),"aggregate conditional fields");
            check(!result.heater_applied()&&!result.fan_rotation(),"aggregate no physical inference");
        }
    }
    // Independent closed-form suffix construction at 32/64-bit carry and
    // exhaustion boundaries. Every retained position must match exactly.
    constexpr auto max_sequence=std::numeric_limits<std::uint64_t>::max();
    constexpr std::uint64_t latest_values[]{0,1,7,8,9,0xffffffffULL,
        0x100000000ULL,0x100000007ULL,max_sequence-1,max_sequence};
    for(bool timed:{false,true}) for(auto latest:latest_values) {
        DiagnosticSnapshot candidate{};
        candidate.session=91;candidate.latest_sequence=latest;
        candidate.count=latest<diagnostic_capacity?static_cast<std::size_t>(latest):diagnostic_capacity;
        candidate.retained_count=candidate.count;
        candidate.evicted=latest-candidate.count;
        if(timed)candidate.evaluated_at=100;
        for(std::size_t i=0;i<candidate.count;++i){
            candidate.entries[i].event={91,latest-candidate.count+1+i,static_cast<Tick>(i),E::startup,0};
            if(timed)candidate.entries[i].age=100-i;
        }
        auto const result=MockLocalUi::project(candidate);
        check(result.status==(timed?D::timed_history:D::historical)&&result.retained==candidate.count&&
            result.evicted==candidate.evicted&&result.session==91&&result.loss_known,"sequence boundary metadata");
        check(candidate.count?(result.latest==candidate.entries[candidate.count-1].event&&
            result.capture_age==candidate.entries[candidate.count-1].age):(!result.latest&&!result.capture_age),
            "sequence boundary latest");
        for(std::size_t i=0;i<candidate.count;++i){
            auto bad=candidate;
            bad.entries[i].event.sequence^=1;
            check(empty_display(MockLocalUi::project(bad)),"every sequence position validated");
        }
        auto bad=candidate;
        bad.evicted^=1;
        check(empty_display(MockLocalUi::project(bad)),"eviction predecessor must be exact");
    }
    std::printf("THERMION_LOCAL_UI_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
