#include "thm/mock_output_gate.hpp"
#include "thm/manual_clock.hpp"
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
constexpr MockGateIdentity identity{7,3,{1,2,3},1};
constexpr MockGateRequest request{identity,1,10};
using R=MockGateReason;
struct Provider {
    MockGateContext value{identity,0,{0,0,false,0},MockEvidence::satisfied};
    bool available{true};
    mutable unsigned reads{};
    ManualClock* advance_clock{};
    static std::optional<MockGateContext> read(void const* p) noexcept {
        auto const& self=*static_cast<Provider const*>(p);
        ++self.reads;
        if(self.advance_clock && !self.advance_clock->advance(1)) return std::nullopt;
        if(!self.available) return std::nullopt;
        return self.value;
    }
    MockGatePort port() const & noexcept { return {this,read}; }
};
void expect(MockOutputGate& gate,MockGateRequest const& req,R reason,char const* label) {
    auto const result=gate.submit(req);
    check(result.reason==reason && result.inhibited() && !result.applied(),label);
}
template<class F> void invalid_context(F change,R reason) {
    ManualClock clock; Provider p; MockOutputGate g(clock.port(),p.port());
    change(p.value);
    expect(g,request,reason,"context denial");
}
struct Adjustable {
    Tick value{};
    static Tick read(void const* p) noexcept { return static_cast<Adjustable const*>(p)->value; }
};
}
static_assert(!std::is_copy_constructible_v<MockOutputGate>);
static_assert(!std::is_convertible_v<MockSafetyDecision,MockGateRequest>);
int main() {
    ManualClock clock; Provider p; MockOutputGate gate(clock.port(),p.port());
    expect(gate,request,R::no_permit,"consistent request still denied");
    expect(gate,request,R::replay,"duplicate request");
    auto req=request; req.sequence=2;
    expect(gate,req,R::no_permit,"new request still denied");
    expect(gate,request,R::replay,"out-of-order");
    check(p.reads==4,"provider read at every submission");
    auto bad=req; bad.sequence=0;
    expect(gate,bad,R::malformed_request,"zero sequence");
    bad=req;bad.identity.config=0;
    expect(gate,bad,R::malformed_request,"invalid request identity");
    p.value.safety.stop_asserted=true;
    expect(gate,req,R::stop_asserted,"STOP dominates replay");
    p.value.safety.stop_asserted=false; p.value.safety.current=fault_bit(MockFault::clock);
    expect(gate,req,R::safety_fault,"current fault");
    p.value.safety.current=0;p.value.safety.latched=fault_bit(MockFault::cooling);
    expect(gate,req,R::safety_fault,"latched fault");
    p.value.safety.latched=0;
    for(auto feedback:{MockEvidence::unknown,MockEvidence::failed,static_cast<MockEvidence>(99)}) {
        p.value.feedback=feedback;expect(gate,req,R::feedback_invalid,"invalid feedback");
    }
    p.value.feedback=MockEvidence::satisfied;
    p.available=false;expect(gate,req,R::context_unavailable,"provider unavailable");
    p.available=true;
    ++p.value.identity.revision;++p.value.identity.authority;
    expect(gate,req,R::retired_identity,"revoked request");
    req.identity=p.value.identity;req.sequence=1;
    expect(gate,req,R::no_permit,"new identity denied");
    check(clock.advance(9),"clock advance");p.value.evaluated_at=9;req.sequence=2;
    expect(gate,req,R::no_permit,"one tick before expiry");
    check(clock.advance(1),"expiry clock");p.value.evaluated_at=10;req.sequence=3;
    expect(gate,req,R::expired_request,"exact expiry");
    check(clock.advance(1),"after expiry clock");p.value.evaluated_at=11;
    expect(gate,req,R::expired_request,"after expiry");
    invalid_context([](auto& x){x.evaluated_at.reset();},R::context_invalid);
    invalid_context([](auto& x){x.evaluated_at=1;},R::context_invalid);
    invalid_context([](auto& x){x.identity.config=0;},R::context_invalid);
    invalid_context([](auto& x){x.identity.authority=0;},R::context_invalid);
    invalid_context([](auto& x){x.identity.sensor.mapping=0;},R::context_invalid);
    invalid_context([](auto& x){x.identity.sensor.calibration=0;},R::context_invalid);
    invalid_context([](auto& x){x.identity.sensor.timebase=0;},R::context_invalid);
    invalid_context([](auto& x){x.identity.revision=0;},R::context_invalid);
    MockOutputGate missing(clock.port(),{});
    expect(missing,request,R::context_unavailable,"missing provider");
    MockOutputGate missing_clock({},p.port());
    expect(missing_clock,request,R::clock_invalid,"missing clock");
    ManualClock advancing; Provider slow; slow.advance_clock=&advancing;
    MockOutputGate slow_gate(advancing.port(),slow.port());
    expect(slow_gate,request,R::context_invalid,"clock changed during provider read");
    Adjustable ac{10}; Provider timed;timed.value.evaluated_at=10;
    MockOutputGate regression({&ac,Adjustable::read},timed.port());
    expect(regression,request,R::expired_request,"time baseline");
    ac.value=9;timed.value.evaluated_at=9;
    expect(regression,request,R::clock_invalid,"time regression");
    ac.value=11;timed.value.evaluated_at=11;
    expect(regression,request,R::clock_invalid,"terminal time fault");
    for(unsigned k=0;k<7;++k) {
        ManualClock c;Provider source;
        source.value.identity={8,4,{2,3,4},2};
        MockOutputGate g(c.port(),source.port());
        auto initial=request;initial.identity=source.value.identity;
        expect(g,initial,R::no_permit,"generation baseline");
        auto& x=source.value.identity;
        if(k==0)--x.config;
        if(k==1)--x.authority;
        if(k==2)--x.sensor.mapping;
        if(k==3)--x.sensor.calibration;
        if(k==4)--x.sensor.timebase;
        if(k==5)--x.revision;
        if(k==6)++x.authority;
        if(k<5)++x.revision;
        expect(g,initial,R::context_regressed,"regression or same revision mutation");
        x=initial.identity;++x.revision;
        expect(g,initial,R::context_regressed,"identity fault terminal");
    }
    ManualClock mc;Provider mp;MockOutputGate max_gate(mc.port(),mp.port());
    auto maximum=request;maximum.sequence=std::numeric_limits<std::uint64_t>::max();
    expect(max_gate,maximum,R::no_permit,"maximum sequence");
    expect(max_gate,request,R::replay,"sequence wrap rejected");
    check(mc.advance(std::numeric_limits<Tick>::max()),"maximum tick");
    mp.value.evaluated_at=std::numeric_limits<Tick>::max();
    maximum.expires_at=std::numeric_limits<Tick>::max();
    expect(max_gate,maximum,R::expired_request,"maximum tick cannot extend expiry");
    std::printf("THERMION_GATE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
