#include "thm/exclusive_mock_output_gate.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=MockGateReason;
constexpr MockGateIdentity id{7,3,{1,2,3},1};
constexpr MockGateRequest request{id,1,10};
template<class T> concept PublicDeny=requires(T& t){t.deny(MockGateResult{},true);};
template<class T> concept PublicBackendAudit=requires(T const& t){t.audit();};
static_assert(!std::is_default_constructible_v<MockActuatorBackend>);
static_assert(!std::is_copy_constructible_v<MockActuatorBackend>);
static_assert(!std::is_move_constructible_v<MockActuatorBackend>);
static_assert(!PublicDeny<MockActuatorBackend>);
static_assert(!PublicBackendAudit<MockActuatorBackend>);
static_assert(!std::is_copy_constructible_v<ExclusiveMockOutputGate>);
static_assert(!std::is_move_constructible_v<ExclusiveMockOutputGate>);
struct Context {
    MockGateContext value{id,0,{0,0,false,0},MockEvidence::satisfied};
    bool available{true};
    ExclusiveMockOutputGate* reenter{};
    mutable std::optional<MockGateResult> nested{};
    static std::optional<MockGateContext> read(void const* p) noexcept{
        auto const& self=*static_cast<Context const*>(p);
        if(self.reenter)self.nested=self.reenter->observe();
        return self.available?std::optional<MockGateContext>(self.value):std::nullopt;
    }
    MockGatePort port() const noexcept{return {this,read};}
};
void denied(MockGateResult r,R expected){
    check(r.reason==expected&&r.inhibited()&&!r.applied(),"gate denial");
}
void audit(ExclusiveMockOutputGate const& gate,std::uint64_t requests,std::uint64_t observations,std::optional<R> reason){
    auto a=gate.audit();
    check(a.requests==requests&&a.observations==observations&&a.last_reason==reason,"backend audit counts and reason");
    check(!a.physical_effect()&&a.physical_feedback()==MockEvidence::unknown,"no physical evidence");
}
void exercise(){
    ManualClock clock;Context c;ExclusiveMockOutputGate gate(clock.port(),c.port());
    audit(gate,0,0,{});
    denied(gate.submit(request),R::no_permit);audit(gate,1,0,R::no_permit);
    denied(gate.submit(request),R::replay);audit(gate,2,0,R::replay);
    denied(gate.observe(),R::no_permit);audit(gate,2,1,R::no_permit);
    auto malformed=request;malformed.sequence=0;
    denied(gate.submit(malformed),R::malformed_request);audit(gate,3,1,R::malformed_request);
    c.reenter=&gate;
    denied(gate.observe(),R::no_permit);
    check(c.nested&&c.nested->reason==R::context_invalid&&c.nested->inhibited()&&!c.nested->applied(),"reentry denied");
    audit(gate,3,2,R::no_permit);c.reenter=nullptr;
    auto saved=gate.audit();saved.requests=0;saved.last_reason.reset();
    audit(gate,3,2,R::no_permit);
    c.value.safety.stop_asserted=true;
    denied(gate.observe(),R::stop_asserted);audit(gate,3,3,R::stop_asserted);
    c.value.safety.stop_asserted=false;
    denied(gate.submit(request),R::retired_authority);audit(gate,4,3,R::retired_authority);
    ++c.value.identity.authority;++c.value.identity.revision;
    auto next=request;next.identity=c.value.identity;
    denied(gate.submit(next),R::no_permit);audit(gate,5,3,R::no_permit);
    c.value.safety.current=fault_bit(MockFault::cooling);
    denied(gate.submit(next),R::safety_fault);audit(gate,6,3,R::safety_fault);
    c.value.safety.current=0;c.value.feedback=MockEvidence::unknown;
    denied(gate.observe(),R::feedback_invalid);audit(gate,6,4,R::feedback_invalid);
    c.available=false;denied(gate.observe(),R::context_unavailable);audit(gate,6,5,R::context_unavailable);
    ManualClock second_clock;Context second_context;
    ExclusiveMockOutputGate second(second_clock.port(),second_context.port());
    audit(second,0,0,{});
    auto max=request;max.sequence=std::numeric_limits<std::uint64_t>::max();
    denied(second.submit(max),R::no_permit);denied(second.submit(request),R::replay);
    audit(second,2,0,R::replay);audit(gate,6,5,R::context_unavailable);
    check(second_clock.advance(10),"advance");
    second_context.value.evaluated_at=10;
    denied(second.submit(max),R::expired_request);audit(second,3,0,R::expired_request);
    ExclusiveMockOutputGate missing_clock({},second_context.port());
    denied(missing_clock.observe(),R::clock_invalid);audit(missing_clock,0,1,R::clock_invalid);
    ExclusiveMockOutputGate missing_context(second_clock.port(),{});
    denied(missing_context.submit(request),R::context_unavailable);audit(missing_context,1,0,R::context_unavailable);
}
}
int main(){exercise();std::printf("THERMION_SOFTWARE_EXCLUSIVE_ACTUATOR %u/%u\n",n-failed,n);return failed?1:0;}
