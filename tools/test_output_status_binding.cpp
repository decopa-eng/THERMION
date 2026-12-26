#include "thm/mock_output_status.hpp"
#include "thm/mock_output_status_reader.hpp"
#include "thm/mock_output_feedback.hpp"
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
};
struct Fixture {
    std::optional<MockOutputHistory> value{};
    mutable unsigned reads{};
    static std::optional<MockOutputHistory> read(void const* p) noexcept {
        auto const& s=*static_cast<Fixture const*>(p);++s.reads;return s.value;
    }
};
template<class T> concept StatusPort=requires(T&& v){static_cast<T&&>(v).status_port();};
template<class T> concept RequestPort=requires(T&& v){static_cast<T&&>(v).request_port();};
}
static_assert(StatusPort<MockOutputStatusWitness const&>);
static_assert(!StatusPort<MockOutputStatusWitness>);
static_assert(RequestPort<MockOutputStatusWitness&>);
static_assert(!RequestPort<MockOutputStatusWitness>);
int main(){
    using R=MockGateReason;
    ManualClock clock;Runtime runtime(clock.port());
    Context source;source.value=MockGateContext{{7,1,{1,2,3},1},0,{0,0,false,0},MockEvidence::satisfied};
    MockOutputGate gate(clock.port(),{&source,Context::read});
    MockOutputStatusWitness witness(gate);
    MockOutputStatusReader reader(witness.status_port());
    auto req=MockGateRequest{source.value->identity,1,5};
    check(!reader.observe(),"no operation not a denial");
    check(mock_output_physical_feedback(witness.status_port())==MockEvidence::unknown,"no feedback");
    check(dispatch_mock_output(runtime,witness.request_port(),req).status==MockDispatchStatus::not_running,"runtime refuses");
    check(!reader.observe()&&source.reads==0,"no fabricated request history");
    check(runtime.initialize()==Result::ok&&runtime.prepare()==Result::ok&&runtime.start()==Result::ok,"runtime setup");
    auto dispatch=dispatch_mock_output(runtime,witness.request_port(),req);
    auto h=reader.observe();
    check(dispatch.gate&&dispatch.gate->reason==R::no_permit&&h&&h->request&&h->request->identity==req.identity&&
          h->request->sequence==req.sequence&&h->request->expires_at==req.expires_at&&
          h->operation==MockOutputOperation::request&&h->result.reason==dispatch.gate->reason,"real gate request history");
    check(h&&!h->physical_effect()&&!h->result.applied()&&h->physical_feedback()==MockEvidence::unknown,"denial not physical off");
    check(source.reads==1,"passive status does not invoke gate");
    check(mock_output_physical_feedback(witness.status_port())==MockEvidence::unknown,"safety cannot infer physical consistency");
    dispatch=dispatch_mock_output(runtime,witness.request_port(),req);h=reader.observe();
    check(dispatch.gate&&dispatch.gate->reason==R::replay&&h&&h->result.reason==R::replay,"replay result replaces history");
    source.value->safety.stop_asserted=true;
    check(witness.observe().reason==R::stop_asserted,"owner observes STOP");
    h=reader.observe();
    check(h&&h->operation==MockOutputOperation::observation&&!h->request&&h->result.reason==R::stop_asserted,"observation not request");
    check(!h->physical_effect()&&mock_output_physical_feedback(witness.status_port())==MockEvidence::unknown,"STOP not physical proof");
    source.value.reset();
    check(witness.observe().reason==R::context_unavailable,"context loss");
    h=reader.observe();check(h&&!h->request&&h->result.reason==R::context_unavailable,"no stale request retained");
    auto const reads=source.reads;
    check(reader.observe().has_value()&&source.reads==reads,"historical repeated read");
    Fixture f;MockOutputStatusReader supplied({&f,Fixture::read});
    check(!supplied.observe()&&f.reads==1,"missing provider result");
    f.value=MockOutputHistory{MockOutputOperation::request,req,{R::expired_request}};
    check(supplied.observe().has_value()&&f.reads==2,"one read valid history");
    f.value.reset();check(!supplied.observe()&&f.reads==3,"no cached fallback");
    f.value=MockOutputHistory{MockOutputOperation::observation,req,{R::no_permit}};
    check(!supplied.observe(),"observation with request");
    f.value=MockOutputHistory{MockOutputOperation::request,std::nullopt,{R::no_permit}};
    check(!supplied.observe(),"request without record");
    f.value=MockOutputHistory{MockOutputOperation::observation,std::nullopt,{R::replay}};
    check(!supplied.observe(),"observation with request-only result");
    f.value=MockOutputHistory{MockOutputOperation::request,req,{static_cast<R>(255)}};
    check(!supplied.observe(),"unknown reason");
    f.value=MockOutputHistory{static_cast<MockOutputOperation>(255),req,{R::no_permit}};
    check(!supplied.observe(),"unknown operation");
    check(mock_output_physical_feedback({&f,Fixture::read})==MockEvidence::unknown,"malformed not feedback");
    check(!MockOutputStatusReader({}).observe(),"absent port");
    check(!MockOutputStatusReader({nullptr,Fixture::read}).observe(),"absent context");
    check(!MockOutputStatusReader({&f,nullptr}).observe(),"absent function");
    std::printf("THERMION_OUTPUT_STATUS_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
