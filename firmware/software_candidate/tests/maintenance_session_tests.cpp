#include "thm/maintenance_intent_owner.hpp"
#include "thm/maintenance_admission_owner.hpp"
#include "thm/maintenance_session.hpp"
#include "thm/flash_lease_owner.hpp"
#include "thm/mock_sensor.hpp"
#include <cstdio>
#include <type_traits>
namespace c=thm::candidate;
namespace {
unsigned n{},fail{};
void check(bool ok,char const* label){++n;if(!ok){++fail;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr thm::MockSensorConfig cfg{11,22,{1,2,3},5,1};
using E=thm::MockEvidence;using R=c::LeaseResult;
struct Fixture {
    thm::MockModes modes{7};
    thm::MockSafety safety{{cfg,7,100,100}};
    thm::MockSensor sensor{cfg};
    c::FlashLeaseOwner storage;
    c::MaintenanceModeEvidence mode{{0,7,true,true},true,true};
    c::MaintenanceSafetyEvidence safe{};
    bool mode_available{true},safety_available{true};
    unsigned mode_reads{},safety_reads{};
    c::MaintenanceIntentOwner intents{modes,{this,[](void* p) noexcept -> std::optional<c::MaintenanceModeEvidence>{
        auto& f=*static_cast<Fixture*>(p);++f.mode_reads;
        return f.mode_available?std::optional{f.mode}:std::nullopt;
    }}};
    c::MaintenanceAdmissionOwner admission{safety,{this,[](void* p) noexcept -> std::optional<c::MaintenanceSafetyEvidence>{
        auto& f=*static_cast<Fixture*>(p);++f.safety_reads;
        return f.safety_available?std::optional{f.safe}:std::nullopt;
    }}};
    c::MaintenanceSession update{intents.port(),admission.port(),storage.port()};
    void tick(c::Tick t,std::uint64_t seq){
        mode.mode.now=t;
        check(sensor.submit({thm::SensorRole::chamber,11,cfg.epoch,seq,seq,t,thm::Acquisition::valid,20,1},t)==thm::SampleStatus::valid,"chamber");
        check(sensor.submit({thm::SensorRole::element,22,cfg.epoch,seq,seq,t,thm::Acquisition::valid,20,1},t)==thm::SampleStatus::valid,"element");
        auto v=modes.observe(mode.mode);
        safe.safety.now=t;safe.safety.raw=sensor.snapshot(t);safe.safety.config_generation=7;
        safe.safety.authority_generation=v.generation;safe.safety.stop_asserted=v.stop_asserted();
        safe.safety.deadline=safe.safety.cooling=safe.safety.protection=safe.safety.consistency=
            safe.safety.fault_restore=safe.safety.maintenance_clear=E::satisfied;
        safe.heat_authority_revoked=safe.backend_quiescent=E::satisfied;
    }
    c::MaintenanceIntent token(std::uint64_t seq,c::Tick expiry){return {seq,modes.view().generation,7,expiry};}
};
template<class T> concept Port=requires(T&& t){static_cast<T&&>(t).port();};
static_assert(Port<c::MaintenanceIntentOwner&>&&!Port<c::MaintenanceIntentOwner>);
static_assert(Port<c::MaintenanceAdmissionOwner&>&&!Port<c::MaintenanceAdmissionOwner>);
static_assert(!std::is_copy_constructible_v<c::MaintenanceSession>);
}
int main(){
    Fixture f;f.tick(0,1);auto t=f.token(1,5);
    check(!f.update.begin(t,0)&&f.storage.state()==c::LeaseState::idle,"explicit intent required");
    f.mode.local_authorized=false;check(!f.intents.request(t,0),"local authorization required");
    f.mode.local_authorized=true;f.mode.quiescent=false;check(!f.intents.request(t,0),"quiescence required");
    f.mode.quiescent=true;auto wrong=t;++wrong.mode_generation;
    check(!f.intents.request(wrong,0),"mode generation exact");
    wrong=t;wrong.config_generation=8;check(!f.intents.request(wrong,0),"config exact");
    wrong=t;wrong.expiry=0;check(!f.intents.request(wrong,0),"exclusive expiry");
    check(f.intents.request(t,0)==t,"explicit intent");
    f.safe.heat_authority_revoked=E::unknown;
    check(!f.update.begin(t,0)&&f.storage.state()==c::LeaseState::idle,"unknown heat revocation");
    f.safe.heat_authority_revoked=E::satisfied;f.safe.backend_quiescent=E::failed;
    check(!f.update.begin(t,0),"backend not quiescent");
    f.safe.backend_quiescent=E::satisfied;
    auto ticket=f.update.begin(t,0);
    check(ticket.has_value()&&f.storage.state()==c::LeaseState::held,"admitted simulated lease");
    check(!f.update.begin(t,0),"no double begin");
    auto m=f.mode_reads,s=f.safety_reads;
    check(f.update.poll(0)==R::held&&f.mode_reads==m+1&&f.safety_reads==s+1,"live rechecks");
    if(!ticket)return 1;
    f.mode.local_authorized=false;
    check(f.update.poll(0)==R::draining,"authorization withdrawal drains");
    f.mode.local_authorized=true;
    check(f.update.poll(0)==R::draining,"no revival");
    check(f.update.complete({ticket->sequence+1},true,0)==R::refused,"wrong completion");
    check(f.update.complete(*ticket,false,0)==R::draining,"must drain");
    check(f.update.complete(*ticket,true,0)==R::released,"explicit cleanup");
    check(!f.intents.request(t,0)&&!f.update.begin(t,0),"retired intent replay");
    t=f.token(2,5);check(f.intents.request(t,0)==t,"new intent");
    ticket=f.update.begin(t,0);check(ticket.has_value(),"new lease");if(!ticket)return 1;
    check(f.update.complete(*ticket,true,0)==R::released,"normal completion");
    check(!f.update.begin(t,0),"same intent cannot restart after completion");
    f.intents.revoke();t=f.token(3,2);check(f.intents.request(t,0)==t,"third intent");
    ticket=f.update.begin(t,0);check(ticket.has_value(),"third lease");if(!ticket)return 1;
    f.tick(2,2);check(f.update.poll(2)==R::draining,"expiry drains");
    check(f.update.complete(*ticket,true,2)==R::released,"expiry cleanup");
    t=f.token(4,8);check(f.intents.request(t,2)==t,"fourth intent");
    ticket=f.update.begin(t,2);check(ticket.has_value(),"fourth lease");if(!ticket)return 1;
    f.modes.stop();f.tick(3,3);
    check(f.update.poll(3)==R::draining,"new STOP generation retires old intent");
    check(f.update.complete(*ticket,true,3)==R::released,"new generation cleanup");
    t=f.token(5,8);check(f.intents.request(t,3)==t,"fifth intent");
    ticket=f.update.begin(t,3);check(ticket.has_value(),"fifth lease");if(!ticket)return 1;
    f.safe.safety.protection=E::unknown;
    check(f.update.poll(3)==R::draining,"actual safety fault drains");
    f.safe.safety.protection=E::satisfied;
    check(f.update.complete(*ticket,true,3)==R::released,"fault cleanup");
    f.intents.revoke();t=f.token(6,8);check(f.intents.request(t,3)==t,"sixth intent");
    check(!f.update.begin(t,3),"latched safety denies");
    Fixture g;g.tick(0,1);auto u=g.token(1,5);
    check(g.intents.request(u,0)==u,"fresh fixture");
    auto a=g.update.begin(u,0);check(a.has_value(),"fresh lease");
    g.safety_available=false;check(g.update.poll(0)==R::draining,"missing safety source");
    g.safety_available=true;check(g.update.poll(0)==R::draining,"missing source not silently restored");
    Fixture h;h.tick(0,1);auto w=h.token(1,5);
    check(h.intents.request(w,0)==w&&h.update.begin(w,0).has_value(),"clock fixture");
    check(h.update.poll({})==R::refused&&h.storage.state()==c::LeaseState::terminal,"missing clock terminal");
    check(!h.intents.current(1),"intent terminal");
    Fixture k;k.tick(0,1);
    auto v=k.modes.view();check(k.modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,v.generation,1,5},k.mode.mode)==thm::ModeResult::admitted_mock,"active mode fixture");
    check(!k.intents.request(k.token(1,5),0),"active mode refused");
    c::MaintenanceSession missing({}, {}, k.storage.port());
    check(!missing.begin(k.token(2,5),0),"absent ports");
    std::printf("THERMION_SOFTWARE_MAINTENANCE %u/%u\n",n-fail,n);
    return fail?1:0;
}
