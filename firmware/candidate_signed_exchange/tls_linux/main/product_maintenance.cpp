#include "product_maintenance.hpp"
#include "thm/configured_update_owner.hpp"
#include "thm/flash_completion_witness.hpp"
#include "thm/maintenance_status_reader.hpp"
#include <cstdio>
#include <cstdlib>

namespace thm::qualification {
namespace {
using namespace candidate;using P=MaintenancePhase;
[[noreturn]] void fail(char const* label){std::fprintf(stderr,"THERMION_PRODUCT_MAINTENANCE_FAIL %s\n",label);std::exit(1);}
void check(bool pass,char const* label){if(!pass)fail(label);}
[[nodiscard]] ImageDigest digest(std::uint8_t n) noexcept {ImageDigest d{};d[0]=n;return d;}
struct Fixture {
    UpdateRequest request{{1,1,1,100},{digest(2),1024,BootSlot::b,1},{1,BootSlot::a,digest(1)}};
    BootEvidence boot{request.rollback,0,BootValidation::confirmed,BootSecurity::verified,true};
    bool safe{true},integrity{true},compatible{true},authorized{true},boot_available{true};
    std::optional<SelectionEvidence> selection{};
    FlashLeaseOwner storage;
    FlashCompletionWitness completion{storage};
    MaintenanceIntentPort mode(){return {this,[](void* p,std::optional<Tick> n) noexcept -> std::optional<MaintenanceIntent>{
        auto& f=*static_cast<Fixture*>(p);return n?std::optional<MaintenanceIntent>{f.request.intent}:std::nullopt;
    }};}
    MaintenanceAdmissionPort admission(){return {this,[](void* p,MaintenanceIntent i,std::optional<Tick> n) noexcept{
        auto& f=*static_cast<Fixture*>(p);return n&&f.safe&&i==f.request.intent;
    }};}
    BootEvidencePort boot_port(){return {this,[](void* p,std::optional<Tick> n) noexcept -> std::optional<BootEvidence>{
        auto& f=*static_cast<Fixture*>(p);if(!n||!f.boot_available)return {};
        auto b=f.boot;b.observed_at=*n;return b;
    }};}
    TransferVerificationPort transfer(){return {this,[](void* p,std::optional<Tick> n) noexcept -> std::optional<VerifiedTransfer>{
        auto& f=*static_cast<Fixture*>(p);if(!n)return {};
        return VerifiedTransfer{f.request.image,f.request.rollback,*n,f.integrity,f.compatible,f.authorized};
    }};}
    MaintenanceConfigPort config(){return {this,[](void* p,UpdateRequest const& r,std::optional<Tick> n) noexcept{
        auto& f=*static_cast<Fixture*>(p);return n&&f.compatible&&r==f.request;
    }};}
    SelectionEvidencePort selected(){return {this,[](void* p) noexcept{return static_cast<Fixture*>(p)->selection;}};}
    MaintenanceSession session{mode(),admission(),completion.port()};
    UpdateRequestOwner update{session,boot_port(),transfer()};
    ConfiguredUpdateOwner owner{update,config(),boot_port(),selected(),completion.evidence()};
    MaintenanceStatusReader reader{owner.status_port()};
    ProductMaintenanceView view(std::optional<Tick> now){
        (void)owner.observe(now);
        return present_product_maintenance(reader.observe(now),now);
    }
    FlashTicket admit(Tick now){auto t=owner.request(request,now);if(!t)fail("expected synthetic lease");return *t;}
    void release(FlashTicket t,Tick now){
        check(owner.complete(t,true,now)==LeaseResult::released,"held lease released");
        check(owner.selection_ready(request,t,now),"exact software selection precondition");
    }
};
void emit(char const* name,ProductMaintenanceView const& v,P phase){
    check(v.phase==phase,"unexpected presentation phase");
    std::printf("THERMION_PRODUCT_MAINTENANCE_STATE {\"schema\":1,\"scope\":\"software_fixture\",\"case\":\"%s\",\"phase\":\"%s\",\"transfer_verified\":%s,\"release_observed\":%s,\"selection_observed\":%s,\"running_observed\":%s,\"installed_image\":null,\"secure_boot\":\"unverified\",\"write_authorized\":false,\"recovery\":\"offline_receipt_required\"}\n",
        name,product_maintenance_phase(v.phase),v.transfer_verified?"true":"false",v.release_observed?"true":"false",
        v.selection_observed?"true":"false",v.running_observed?"true":"false");
}
}
[[noreturn]] void product_maintenance_fixture(){
    Fixture f;
    emit("unavailable",f.view(1),P::unknown);
    f.integrity=false;check(!f.owner.request(f.request,2),"corrupt transfer refused");emit("corrupt",f.view(2),P::refused);
    f.integrity=true;f.compatible=false;check(!f.owner.request(f.request,3),"incompatible refused");emit("incompatible",f.view(3),P::refused);
    f.compatible=true;f.authorized=false;check(!f.owner.request(f.request,4),"unauthorized refused");emit("unauthorized",f.view(4),P::refused);
    f.authorized=true;auto ticket=f.admit(5);emit("verified_transfer",f.view(5),P::admitted_verified_transfer);
    check(!f.owner.request(f.request,6),"duplicate request refused");emit("duplicate",f.view(6),P::admitted_verified_transfer);
    f.safe=false;check(f.owner.poll(7)==LeaseResult::draining,"revocation drains");emit("interrupted",f.view(7),P::draining);
    check(f.owner.complete(ticket,true,8)==LeaseResult::released,"drain clean");
    check(!f.owner.selection_ready(f.request,ticket,8),"drained release never selected");
    emit("drained",f.view(8),P::drained_released);
    Fixture g;auto t=g.admit(10);g.release(t,11);emit("lease_released",g.view(11),P::lease_released);
    g.selection=SelectionEvidence{{t.sequence+1},g.request.image,12};
    emit("wrong_selection",g.view(12),P::lease_released);
    g.selection=SelectionEvidence{t,g.request.image,13};emit("selected",g.view(13),P::selected);
    g.boot.running={2,BootSlot::b,digest(9)};g.boot.validation=BootValidation::pending;
    emit("boot_mismatch",g.view(14),P::unknown);
    // New explicit fixture owner, separate boot sequence after contradiction.
    Fixture h;auto u=h.admit(20);h.release(u,21);h.selection=SelectionEvidence{u,h.request.image,22};
    check(h.view(22).phase==P::selected,"exact selection");
    h.boot.running={2,BootSlot::b,h.request.image.digest};h.boot.validation=BootValidation::pending;
    emit("running_pending",h.view(23),P::running_pending);
    h.boot.validation=BootValidation::confirmed;
    emit("confirmed",h.view(24),P::confirmed);
    check(!h.owner.request(h.request,25),"post-release repeated admission refused");
    emit("clock_lost",h.view({}),P::unknown);
    Fixture k;auto v=k.admit(30);k.release(v,31);k.selection=SelectionEvidence{v,k.request.image,32};
    check(k.view(32).phase==P::selected,"rollback fixture selection");
    k.boot.running={2,BootSlot::b,k.request.image.digest};k.boot.validation=BootValidation::pending;
    check(k.view(33).phase==P::running_pending,"candidate observed before rollback");
    k.boot.validation=BootValidation::rejected;emit("running_rejected",k.view(34),P::running_rejected);
    k.boot.running={3,BootSlot::a,k.request.rollback.digest};k.boot.validation=BootValidation::confirmed;
    emit("rolled_back",k.view(35),P::rolled_back);
    auto stale=k.reader.observe(36);check(present_product_maintenance(stale,36).phase==P::unknown,"stale status cleared");
    auto malformed=k.owner.observe(37);malformed.running=BootIdentity{3,BootSlot::b,digest(9)};
    check(present_product_maintenance(malformed,37).phase==P::unknown,"contradictory running identity");
    std::puts("THERMION_PRODUCT_MAINTENANCE_JOURNEY 17/17 PASS");
    std::fflush(stdout);std::exit(0);
}
}
