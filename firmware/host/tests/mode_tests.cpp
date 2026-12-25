#include "thm/mock_modes.hpp"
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
constexpr ModeEvidence healthy(Tick t=0) {return {t,7,true,true};}
ModeRequest request(MockModes const& m,MockIntent intent=MockIntent::manual_heat) {
    return {intent,MockSource::local,m.view().generation,1,10};
}
using R=ModeResult;
}
static_assert(!std::is_copy_constructible_v<MockModes>);
int main() {
    MockModes m(7);
    check(m.view().stop_asserted()&&!m.view().ready,"startup stopped");
    auto old=request(m);
    check(m.observe(healthy()).ready,"explicit prerequisites");
    check(m.submit(old,healthy())==R::stale_generation,"pre-ready command retired");
    auto first=request(m);
    check(m.submit(first,healthy())==R::admitted_mock,"local synthetic intent");
    check(m.view().intent==MockIntent::manual_heat && m.view().expires_at==10,"intent only");
    check(m.submit(first,healthy())==R::stale_generation,"old accepted request retired");
    auto conflict=request(m,MockIntent::user_fan);
    check(m.submit(conflict,healthy())==R::busy,"no implicit mode switch");
    check(m.submit(conflict,healthy())==R::replay,"denied sequence consumed");
    m.stop();
    check(m.view().stop_asserted()&&!m.view().expires_at,"dedicated STOP");
    check(m.submit(conflict,healthy())==R::stale_generation,"STOP invalidates queued command");
    auto queued=request(m);
    m.stop();
    check(m.submit(queued,healthy())==R::stale_generation,"repeated STOP invalidates pending command");
    auto remote=request(m);remote.source=MockSource::remote;
    check(m.submit(remote,healthy())==R::unsupported,"remote not selected");
    remote.source=MockSource::printer;
    check(m.submit(remote,healthy())==R::unsupported,"printer not selected");
    remote.source=static_cast<MockSource>(99);
    check(m.submit(remote,healthy())==R::unsupported,"unknown source");
    auto invalid=request(m);invalid.sequence=0;
    check(m.submit(invalid,healthy())==R::invalid_request,"zero sequence");
    invalid=request(m,static_cast<MockIntent>(99));
    check(m.submit(invalid,healthy())==R::unsupported,"unknown intent");
    invalid=request(m,MockIntent::stopped);invalid.sequence=2;
    check(m.submit(invalid,healthy())==R::invalid_request,"STOP dedicated");
    for(auto intent:{MockIntent::manual_heat,MockIntent::local_auto,MockIntent::user_fan,MockIntent::drying}) {
        MockModes t(7);
        check(t.observe(healthy()).ready,"mode ready");
        auto cmd=request(t,intent);
        check(t.submit(cmd,healthy())==R::admitted_mock && t.view().intent==intent,"distinct synthetic mode");
        check(t.observe(healthy(9)).intent==intent,"before expiry");
        check(t.observe(healthy(10)).stop_asserted(),"exact expiry revokes");
        check(t.submit(cmd,healthy(10))==R::stale_generation,"expired session replay rejected");
        auto late=request(t,intent);
        check(t.submit(late,healthy(10))==R::expired,"expired new request rejected");
        late.expires_at=20;
        check(t.submit(late,healthy(10))==R::replay,"cannot edit denied sequence");
    }
    for(unsigned k=0;k<3;++k) {
        MockModes t(7);(void)t.observe(healthy());
        auto cmd=request(t);
        check(t.submit(cmd,healthy())==R::admitted_mock,"interruption setup");
        auto before=request(t);
        auto evidence=healthy(1);
        if(k==0)evidence.config_generation=8;
        if(k==1)evidence.local_source_available=false;
        if(k==2)evidence.safety_clear=false;
        check(t.observe(evidence).stop_asserted()&&!t.view().ready,"interruption revokes");
        auto interrupted=request(t);
        check(t.submit(interrupted,evidence)==R::unavailable,"unavailable rejects");
        check(t.observe(healthy(2)).ready&&t.view().stop_asserted(),"recovery not rearm");
        check(t.submit(before,healthy(2))==R::stale_generation,"pre-interruption command rejected");
        check(t.submit(interrupted,healthy(2))==R::stale_generation,"during-interruption command rejected");
        check(t.submit(request(t),healthy(2))==R::admitted_mock,"explicit fresh command");
    }
    MockModes time(7);(void)time.observe(healthy(2));
    check(time.submit(request(time),healthy(2))==R::admitted_mock,"clock setup");
    check(time.observe(healthy(1)).terminal&&time.view().stop_asserted(),"clock regression terminal");
    time.stop();
    check(time.submit(request(time),healthy(3))==R::terminal,"cannot restore terminal time");
    MockModes missing(7);
    auto e=healthy();e.now.reset();
    check(missing.observe(e).terminal,"missing time terminal");
    MockModes bad(0);
    check(bad.submit(request(bad),healthy())==R::terminal,"invalid config terminal");
    MockModes max(7);(void)max.observe(healthy());
    auto cmd=request(max);cmd.sequence=std::numeric_limits<std::uint64_t>::max();
    check(max.submit(cmd,healthy())==R::admitted_mock,"max sequence accepted once");
    check(max.submit(cmd,healthy())==R::stale_generation,"max retired");
    std::printf("THERMION_MODE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
