#include "thm/mock_gate_config.hpp"
#include "thm/mock_configured_gate_context.hpp"
#include "thm/mock_output_gate.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
struct Storage {
    std::optional<MockConfigRecord> value{MockConfigRecord{mock_config_schema,7,{true,1}}};
    ConfigCommit result{ConfigCommit::committed};
    static ConfigRead read(void* p) noexcept {
        auto const& s=*static_cast<Storage*>(p);
        return {s.value?ConfigReadStatus::record:ConfigReadStatus::unavailable,s.value};
    }
    static ConfigCommit commit(void* p,MockConfigRecord const& prior,MockConfigRecord const& next) noexcept {
        auto& s=*static_cast<Storage*>(p);
        if(s.value!=prior)return ConfigCommit::not_committed;
        if(s.result==ConfigCommit::committed)s.value=next;
        return s.result;
    }
    ConfigStoragePort port() noexcept{return {this,read,commit};}
};
struct Context {
    std::optional<MockGateContext> value{};
    mutable unsigned reads{};
    static std::optional<MockGateContext> read(void const* p) noexcept {
        auto const& s=*static_cast<Context const*>(p);++s.reads;return s.value;
    }
    MockGatePort port() const noexcept{return {this,read};}
};
struct ConfigFixture {
    std::optional<MockConfigRecord> value{};
    mutable unsigned reads{};
    static std::optional<MockConfigRecord> read(void const* p) noexcept {
        auto const& s=*static_cast<ConfigFixture const*>(p);++s.reads;return s.value;
    }
};
template<class T> concept ConfigPort=requires(T&& v){gate_config_port(static_cast<T&&>(v));};
template<class T> concept ContextPort=requires(T&& v){static_cast<T&&>(v).port();};
void expect(MockGateResult result,MockGateReason reason,char const* label){
    check(result.reason==reason&&result.inhibited()&&!result.applied(),label);
}
}
static_assert(ConfigPort<MockConfig const&>);
static_assert(!ConfigPort<MockConfig>);
static_assert(ContextPort<MockConfiguredGateContext const&>);
static_assert(!ContextPort<MockConfiguredGateContext>);
int main(){
    using R=MockGateReason;
    ManualClock clock;Storage store;MockConfig config(store.port());
    Context source;source.value=MockGateContext{{7,1,{1,2,3},1},0,{0,0,false,0},MockEvidence::satisfied};
    MockConfiguredGateContext adapter(source.port(),gate_config_port(config));
    MockOutputGate gate(clock.port(),adapter.port());
    expect(gate.observe(),R::context_unavailable,"unloaded config");
    check(config.reload().status==ConfigStatus::loaded,"load");
    expect(gate.observe(),R::retired_authority,"first recovered authority retired");
    source.value->identity.authority=2;source.value->identity.revision=2;
    expect(gate.observe(),R::no_permit,"new authority still denied");
    auto req=MockGateRequest{source.value->identity,1,10};
    expect(gate.submit(req),R::no_permit,"matched request no permit");
    expect(gate.submit(req),R::replay,"replay");
    check(config.update({7,{true,2},true}).status==ConfigStatus::committed,"config generation advances");
    expect(gate.observe(),R::context_unavailable,"old context mismatch");
    source.value->identity.config=8;source.value->identity.revision=3;
    expect(gate.observe(),R::retired_authority,"generation match not rearm");
    source.value->identity.authority=3;source.value->identity.revision=4;
    expect(gate.submit(req),R::retired_identity,"old request denied");
    expect(gate.observe(),R::no_permit,"fresh context still inhibited");
    store.result=ConfigCommit::unknown;
    check(config.update({8,{true,3},true}).status==ConfigStatus::uncertain,"uncertain storage");
    expect(gate.observe(),R::context_unavailable,"uncertain config unavailable");
    check(config.reload().status==ConfigStatus::loaded,"explicit reload");
    expect(gate.observe(),R::retired_authority,"reloaded config not permission");
    source.value->identity.authority=4;source.value->identity.revision=5;
    source.value->safety.stop_asserted=true;
    expect(gate.observe(),R::stop_asserted,"STOP preserved");
    source.value->safety.stop_asserted=false;
    source.value->identity.authority=5;source.value->identity.revision=6;
    source.value->safety.current=fault_bit(MockFault::protection);
    expect(gate.observe(),R::safety_fault,"safety fault preserved");
    source.value->safety.current=0;
    source.value->identity.authority=6;source.value->identity.revision=7;
    source.value->feedback=MockEvidence::unknown;
    expect(gate.observe(),R::feedback_invalid,"unknown feedback preserved");
    ConfigFixture fixture;MockConfiguredGateContext other(source.port(),{&fixture,ConfigFixture::read});
    auto n=source.reads;
    check(!other.port().current()&&fixture.reads==1&&source.reads==n+1,"one read each");
    fixture.value=MockConfigRecord{0,8,{true,1}};
    check(!other.port().current(),"invalid schema");
    fixture.value=MockConfigRecord{mock_config_schema,0,{true,1}};
    check(!other.port().current(),"zero generation");
    fixture.value=MockConfigRecord{mock_config_schema,8,{true,4}};
    check(!other.port().current(),"invalid preference");
    fixture.value=MockConfigRecord{mock_config_schema,8,{false,1}};
    check(!other.port().current(),"invalid disabled detail");
    fixture.value=MockConfigRecord{mock_config_schema,8,{true,1}};
    check(other.port().current().has_value(),"valid record preserves context");
    fixture.value.reset();check(!other.port().current(),"no cached fallback");
    MockConfiguredGateContext absent(source.port(),{});
    check(!absent.port().current(),"absent config");
    MockConfiguredGateContext absent_upstream({},gate_config_port(config));
    check(!absent_upstream.port().current(),"absent upstream");
    std::printf("THERMION_GATE_CONFIG_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
