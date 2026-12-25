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
    expect(gate,req,R::retired_authority,"first recovered generation retired even if newer");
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
    // Every observed interruption retires the current authority. A newer
    // context revision alone is insufficient. A fresh synthetic authority
    // is still not a permit.
    for(unsigned k=0;k<6;++k) {
        ManualClock c; Provider source; MockOutputGate g(c.port(),source.port());
        expect(g,request,R::no_permit,"retirement baseline");
        R reason=R::stop_asserted;
        if(k==0) source.value.safety.stop_asserted=true;
        if(k==1) {source.value.safety.current=fault_bit(MockFault::cooling);reason=R::safety_fault;}
        if(k==2) {source.value.safety.latched=fault_bit(MockFault::clock);reason=R::safety_fault;}
        if(k==3) {source.value.feedback=MockEvidence::unknown;reason=R::feedback_invalid;}
        if(k==4) {source.available=false;reason=R::context_unavailable;}
        if(k==5) {source.value.evaluated_at.reset();reason=R::context_invalid;}
        expect(g,request,reason,"interrupt retires authority");
        source.value.safety={0,0,false,0};
        source.value.feedback=MockEvidence::satisfied;
        source.available=true;source.value.evaluated_at=0;
        auto fresh=request;fresh.sequence=2;
        expect(g,fresh,R::retired_authority,"same generation cannot recover");
        ++source.value.identity.revision;
        fresh.identity=source.value.identity;
        expect(g,fresh,R::retired_authority,"revision only insufficient");
        ++source.value.identity.config;++source.value.identity.revision;
        fresh.identity=source.value.identity;
        expect(g,fresh,R::retired_authority,"config only insufficient");
        ++source.value.identity.authority;++source.value.identity.revision;
        fresh.identity=source.value.identity;
        expect(g,fresh,R::no_permit,"new authority still denied");
        expect(g,request,R::retired_identity,"old identity rejected");
    }
    ManualClock first_clock;Provider first_source;first_source.available=false;
    MockOutputGate first_gate(first_clock.port(),first_source.port());
    expect(first_gate,request,R::context_unavailable,"initial source loss");
    first_source.available=true;
    expect(first_gate,request,R::retired_authority,"first recovered identity retired");
    ++first_source.value.identity.authority;++first_source.value.identity.revision;
    auto fresh=request;fresh.identity=first_source.value.identity;
    expect(first_gate,fresh,R::no_permit,"new generation after unknown startup");
    ManualClock stop_clock;Provider stop_source;stop_source.value.safety.stop_asserted=true;
    MockOutputGate stop_gate(stop_clock.port(),stop_source.port());
    expect(stop_gate,request,R::stop_asserted,"startup STOP");
    stop_source.value.safety.stop_asserted=false;
    expect(stop_gate,request,R::retired_authority,"startup STOP retires first authority");
    ManualClock limit_clock;Provider limit_source;
    limit_source.value.identity.authority=std::numeric_limits<std::uint64_t>::max();
    auto limit_req=request;limit_req.identity=limit_source.value.identity;
    MockOutputGate limit_gate(limit_clock.port(),limit_source.port());
    limit_source.value.safety.stop_asserted=true;
    expect(limit_gate,limit_req,R::stop_asserted,"retire maximum generation");
    limit_source.value.safety.stop_asserted=false;
    ++limit_source.value.identity.revision;limit_req.identity=limit_source.value.identity;
    expect(limit_gate,limit_req,R::retired_authority,"maximum authority not recycled");
    limit_source.value.identity.authority=1;++limit_source.value.identity.revision;
    expect(limit_gate,limit_req,R::context_regressed,"wrapped authority terminal");
    // Even an unavailable provider must be followed by a clock read.
    struct Loss {
        Adjustable* clock;
        static std::optional<MockGateContext> read(void const* p) noexcept {
            auto const& self=*static_cast<Loss const*>(p);
            --self.clock->value;
            return std::nullopt;
        }
    };
    Adjustable loss_time{10}; Loss loss{&loss_time};
    MockOutputGate loss_gate({&loss_time,Adjustable::read},{&loss,Loss::read});
    expect(loss_gate,request,R::clock_invalid,"rollback during unavailable provider read");
    loss_time.value=20;
    expect(loss_gate,request,R::clock_invalid,"unavailable rollback terminal");
    // Observation does not require an output request and consumes no sequence.
    ManualClock event_clock; Provider event_source;
    MockOutputGate event_gate(event_clock.port(),event_source.port());
    auto observed=event_gate.observe();
    check(observed.reason==R::no_permit && observed.inhibited() && !observed.applied(),"healthy observation denies");
    expect(event_gate,request,R::no_permit,"observation did not consume sequence");
    event_source.value.safety.stop_asserted=true;
    check(event_gate.observe().reason==R::stop_asserted,"STOP observed without request");
    event_source.value.safety.stop_asserted=false;
    expect(event_gate,request,R::retired_authority,"unrequested STOP retires authority");
    ++event_source.value.identity.authority;++event_source.value.identity.revision;
    auto newer=request;newer.identity=event_source.value.identity;
    expect(event_gate,newer,R::no_permit,"explicit newer generation");
    event_source.available=false;
    check(event_gate.observe().reason==R::context_unavailable,"loss observed without request");
    event_source.available=true;
    ++event_source.value.identity.authority;++event_source.value.identity.revision;
    newer.identity=event_source.value.identity;
    check(event_gate.observe().reason==R::retired_authority,"unobserved recovery generation retired");
    expect(event_gate,newer,R::retired_authority,"recovery generation cannot be reused");
    ++event_source.value.identity.authority;++event_source.value.identity.revision;
    newer.identity=event_source.value.identity;
    expect(event_gate,newer,R::no_permit,"post-recovery generation still denied");
    std::printf("THERMION_GATE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
