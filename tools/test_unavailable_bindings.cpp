// Original host-only integration of actual unavailable providers and mock owners.
// No GPIO, flash, real sensor data, positive permit or target execution.
#include "thm/mock_board.hpp"
#include "thm/mock_hal.hpp"
#include "thm/mock_unavailable_storage.hpp"
#include "thm/mock_config.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_output_gate.hpp"
#include "thm/mock_local_ui.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){
    ++checks;
    if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
struct Receiver {
    unsigned intents{},stops{};
    static ModeResult intent(void* p,ModeRequest const&) noexcept {
        ++static_cast<Receiver*>(p)->intents;return ModeResult::unavailable;
    }
    static void stop(void* p) noexcept {++static_cast<Receiver*>(p)->stops;}
};
struct Context {
    MockHal const& hal;
    ManualClock const& clock;
    MockSafetyDecision safety{};
    MockGateIdentity identity{};
    static std::optional<MockGateContext> read(void const* p) noexcept {
        auto const& x=*static_cast<Context const*>(p);
        return MockGateContext{x.identity,x.clock.port().now(),x.safety,x.hal.feedback()};
    }
};
}
int main(){
    MockBoard board;MockHal hal(board);MockUnavailableStorage storage;
    constexpr MockSensorConfig sc{11,22,{1,2,3},10,2};
    constexpr auto good=MockEvidence::satisfied;
    ManualClock clock;
    MockSensor sensor(sc);MockSafety safety({sc,7,100,200});
    MockConfig config(storage.config());
    Receiver receiver;MockLocalUi ui(12,{&receiver,Receiver::intent},{&receiver,Receiver::stop});
    Context ctx{hal,clock,{}, {7,1,sc.epoch,1}};
    MockOutputGate gate(clock.port(),{&ctx,Context::read});
    for(unsigned i=0;i<16;++i){
        auto const now=clock.port().now();
        // Explicit fixture composition; missing optional values are not submitted.
        for(auto role:{SensorRole::chamber,SensorRole::element}){
            auto const value=hal.raw(role);
            check(!value,"unavailable HAL raw");
            if(value)(void)sensor.submit(*value,now);
        }
        auto const raw=sensor.snapshot(now);
        check(raw.status==SnapshotStatus::incomplete_or_invalid&&!raw.channels[0].raw&&!raw.channels[1].raw,"no fabricated sample");
        auto const filtered=sensor.control_snapshot(now);
        check(!filtered.channels[0]&&!filtered.channels[1],"no derived sample");
        ctx.safety=safety.evaluate({now,raw,7,1,false,good,hal.feedback(),good,good,good,good});
        check(ctx.safety.inhibited()&&(ctx.safety.current&fault_bit(MockFault::cooling))!=0,"unknown feedback inhibits safety");
        auto const denied=gate.submit({ctx.identity,static_cast<std::uint64_t>(i)+1,100});
        check(denied.inhibited()&&!denied.applied()&&denied.reason==MockGateReason::safety_fault,"live safety reaches gate");
        // Isolate the feedback path using a separate mock gate and clean synthetic safety value.
        Context isolated{hal,clock,{0,0,false,0},ctx.identity};
        MockOutputGate feedback_gate(clock.port(),{&isolated,Context::read});
        auto const result=feedback_gate.observe();
        check(result.reason==MockGateReason::feedback_invalid&&!result.applied(),"unknown HAL feedback denies gate independently");
        auto const reload=config.reload();
        check(reload.status==ConfigStatus::unavailable&&!reload.confirmed&&!config.view(),"storage unavailable not default config");
        auto const update=config.update({1,{true,2},true});
        check(update.status==ConfigStatus::unavailable&&!update.accepted&&!update.persistence_requested&&!config.view(),"no commit from unavailable storage");
        auto const input=hal.local_input();
        check(!input&&!hal.input_available(),"HAL input absent");
        if(input)(void)ui.input(*input);
        check(receiver.intents==0,"no phantom UI command");
        check(clock.advance(1),"logical tick");
    }
    // Loss is an explicit composition action, not inferred from missing event alone.
    auto const loss=ui.notify_loss();
    check(loss.status==LocalInputStatus::stream_lost&&loss.loss_stop==LocalStopStatus::delivered_mock&&receiver.stops==1,"explicit local loss stops");
    check(ui.input({12,1,1,MockIntent::manual_heat,100,false}).status==LocalInputStatus::stream_lost&&receiver.intents==0,"lost UI stream rejects later fixture");
    std::printf("THERMION_UNAVAILABLE_BINDINGS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
