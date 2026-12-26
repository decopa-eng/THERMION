#include "thm/mock_output_request.hpp"
#include "thm/mock_runtime_output_request.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
struct Context {
    std::optional<MockGateContext> value{};
    mutable unsigned reads{};
    static std::optional<MockGateContext> read(void const* p) noexcept {
        auto const& s=*static_cast<Context const*>(p);++s.reads;return s.value;
    }
    MockGatePort port() const& noexcept{return {this,read};}
};
template<class T> concept HasPort=requires(T&& r){output_request_port(static_cast<T&&>(r));};
void forwarded(MockDispatchResult r,MockGateReason reason,char const* label){
    check(r.status==MockDispatchStatus::forwarded_denied&&r.gate&&r.gate->reason==reason&&
          r.gate->inhibited()&&!r.gate->applied()&&!r.applied(),label);
}
void refused(MockDispatchResult r,char const* label){
    check(r.status==MockDispatchStatus::not_running&&!r.gate&&!r.applied(),label);
}
}
static_assert(HasPort<MockOutputGate&>);
static_assert(!HasPort<MockOutputGate>);
static_assert(!HasPort<MockOutputGate const&>);
int main(){
    using R=MockGateReason;
    ManualClock clock;Runtime runtime(clock.port());
    Context source;source.value=MockGateContext{{7,1,{1,2,3},1},0,{0,0,false,0},MockEvidence::satisfied};
    MockOutputGate gate(clock.port(),source.port());
    auto port=output_request_port(gate);
    auto req=MockGateRequest{source.value->identity,1,5};
    refused(dispatch_mock_output(runtime,port,req),"constructed refuses");
    check(runtime.initialize()==Result::ok,"initialize");
    refused(dispatch_mock_output(runtime,port,req),"initialized refuses");
    check(runtime.prepare()==Result::ok,"prepare");
    refused(dispatch_mock_output(runtime,port,req),"ready refuses");
    check(source.reads==0,"no gate callback before running");
    check(runtime.start()==Result::ok,"start");
    forwarded(dispatch_mock_output(runtime,port,req),R::no_permit,"actual gate denial");
    check(source.reads==1,"one actual gate read");
    forwarded(dispatch_mock_output(runtime,port,req),R::replay,"actual sequence replay");
    req.sequence=2;
    source.value->safety.stop_asserted=true;
    forwarded(dispatch_mock_output(runtime,port,req),R::stop_asserted,"live STOP");
    source.value->safety.stop_asserted=false;
    forwarded(dispatch_mock_output(runtime,port,req),R::retired_authority,"STOP retires authority");
    source.value->identity.authority=2;source.value->identity.revision=2;
    forwarded(dispatch_mock_output(runtime,port,req),R::retired_identity,"obsolete request");
    req.identity=source.value->identity;
    source.value->feedback=MockEvidence::unknown;
    forwarded(dispatch_mock_output(runtime,port,req),R::feedback_invalid,"unknown feedback");
    source.value->feedback=MockEvidence::satisfied;
    source.value->identity.authority=3;source.value->identity.revision=3;
    req.identity=source.value->identity;
    check(clock.advance(5),"advance");
    source.value->evaluated_at=5;
    forwarded(dispatch_mock_output(runtime,port,req),R::expired_request,"exclusive expiry");
    req.expires_at=10;
    source.value.reset();
    forwarded(dispatch_mock_output(runtime,port,req),R::context_unavailable,"missing context");
    forwarded(dispatch_mock_output(runtime,{},req),R::context_unavailable,"missing port");
    forwarded(dispatch_mock_output(runtime,{&gate,nullptr},req),R::context_unavailable,"missing function");
    auto const reads=source.reads;
    check(runtime.request_stop()==Result::ok,"request stop");
    refused(dispatch_mock_output(runtime,port,req),"quiescing refuses");
    check(runtime.finish_stop()==Result::ok,"finish stop");
    refused(dispatch_mock_output(runtime,port,req),"stopped refuses");
    check(source.reads==reads,"no gate callback after stop");
    Runtime bad({});check(bad.initialize()==Result::invalid_transition,"faulted runtime");
    refused(dispatch_mock_output(bad,port,req),"faulted refuses");
    check(runtime.steps()==0,"dispatch never fabricates runtime progress");
    std::printf("THERMION_OUTPUT_REQUEST_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
