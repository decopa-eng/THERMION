#include "thm/mock_mode_status.hpp"
#include "thm/mock_mode_status_reader.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
template<class T> concept HasPort=requires(T&& r){mode_status_port(static_cast<T&&>(r));};
struct Provider {
    std::optional<ModeView> value{};
    mutable unsigned calls{};
    static std::optional<ModeView> read(void const* p) noexcept {
        auto const& self=*static_cast<Provider const*>(p);++self.calls;return self.value;
    }
};
}
static_assert(HasPort<MockModes&>);
static_assert(HasPort<MockModes const&>);
static_assert(!HasPort<MockModes>);
static_assert(!HasPort<MockModes const>);
int main(){
    MockModes modes(7);
    MockModeStatusReader reader(mode_status_port(modes));
    auto s=reader.observe();
    check(s&&s->stop_asserted&&!s->ready&&!s->terminal&&!s->last_requested_intent,"initial stopped unknown request");
    ModeEvidence e{1,7,true,true};
    auto v=modes.observe(e);
    s=reader.observe();
    check(s&&s->ready&&s->stop_asserted&&s->generation==v.generation,"ready does not imply rearm");
    check(modes.submit({MockIntent::manual_heat,MockSource::remote,v.generation,1,5},e)==ModeResult::unsupported,"remote denied");
    s=reader.observe();
    check(s&&s->stop_asserted&&!s->last_requested_intent,"no fabricated denied request");
    check(modes.submit({MockIntent::local_auto,MockSource::local,v.generation,1,5},e)==ModeResult::admitted_mock,"local synthetic intent");
    s=reader.observe();
    check(s&&s->admitted_intent==MockIntent::local_auto&&!s->stop_asserted&&s->intent_expiry==5&&!s->last_requested_intent,"admitted intent only");
    auto const admitted_generation=modes.view().generation;
    check(s&&s->generation==admitted_generation,"actual generation");
    e.now=5;
    s=reader.observe();
    check(s&&s->intent_expiry==5&&modes.view().generation==admitted_generation,"passive read not expiry evaluation");
    v=modes.observe(e);s=reader.observe();
    check(s&&s->stop_asserted&&!s->intent_expiry&&s->generation!=admitted_generation,"owner evaluates expiry");
    check(modes.submit({MockIntent::user_fan,MockSource::local,admitted_generation,2,8},e)==ModeResult::stale_generation,"old generation rejected");
    check(modes.submit({MockIntent::user_fan,MockSource::local,v.generation,1,8},e)==ModeResult::admitted_mock,"new generation intent");
    modes.stop();s=reader.observe();
    check(s&&s->stop_asserted&&!s->intent_expiry,"explicit stop");
    e.safety_clear=false;v=modes.observe(e);s=reader.observe();
    check(s&&s->stop_asserted&&!s->ready&&s->generation==v.generation,"safety loss");
    e.safety_clear=true;v=modes.observe(e);s=reader.observe();
    check(s&&s->ready&&s->stop_asserted,"recovery does not restore intent");
    e.now=4;(void)modes.observe(e);s=reader.observe();
    check(s&&s->terminal&&s->stop_asserted&&!s->ready,"clock regression terminal");
    MockModes invalid(0);s=MockModeStatusReader(mode_status_port(invalid)).observe();
    check(s&&s->terminal&&s->stop_asserted,"invalid config terminal");
    Provider p;MockModeStatusReader supplied({&p,Provider::read});
    check(!supplied.observe()&&p.calls==1,"missing view");
    p.value=ModeView{MockIntent::stopped,1,true,false,{}};
    check(supplied.observe().has_value()&&p.calls==2,"one read");
    p.value.reset();check(!supplied.observe()&&p.calls==3,"no cache fallback");
    p.value=ModeView{MockIntent::stopped,0,false,false,{}};
    check(!supplied.observe(),"zero generation");
    p.value=ModeView{MockIntent::stopped,1,true,false,5};
    check(!supplied.observe(),"stopped with expiry");
    p.value=ModeView{MockIntent::manual_heat,1,false,false,5};
    check(!supplied.observe(),"unready intent");
    p.value=ModeView{MockIntent::manual_heat,1,true,false,{}};
    check(!supplied.observe(),"missing expiry");
    p.value=ModeView{MockIntent::manual_heat,1,true,false,0};
    check(!supplied.observe(),"zero expiry");
    p.value=ModeView{MockIntent::stopped,1,true,true,{}};
    check(!supplied.observe(),"terminal ready");
    p.value=ModeView{static_cast<MockIntent>(255),1,true,false,5};
    check(!supplied.observe(),"unknown intent");
    check(!MockModeStatusReader({}).observe(),"absent provider");
    check(!MockModeStatusReader({nullptr,Provider::read}).observe(),"absent context");
    check(!MockModeStatusReader({&p,nullptr}).observe(),"absent callback");
    std::printf("THERMION_MODE_STATUS_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
