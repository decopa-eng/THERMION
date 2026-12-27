#include "thm/boot_evidence_owner.hpp"
#include "thm/update_request_owner.hpp"
#include "thm/update_request_client.hpp"
#include "thm/flash_lease_owner.hpp"
#include <cstdio>
#include <type_traits>
namespace c=thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=c::LeaseResult;
constexpr c::ImageDigest digest(std::uint8_t x){c::ImageDigest d{};d[0]=x;return d;}
struct Fixture {
    c::BootEvidence boot{{1,c::BootSlot::a,digest(1)},0,c::BootValidation::confirmed,c::BootSecurity::verified,true};
    c::UpdateRequest req{{1,2,3,10},{digest(2),128,c::BootSlot::b,4},boot.running};
    c::VerifiedTransfer transfer{req.image,req.rollback,0,true,true,true};
    bool boot_available{true},transfer_available{true},mode_available{true},safe{true};
    unsigned boot_reads{},transfer_reads{},mode_reads{},safety_reads{};
    c::FlashLeaseOwner storage;
    c::BootEvidenceOwner platform{{this,[](void* p) noexcept -> std::optional<c::BootEvidence>{
        auto& f=*static_cast<Fixture*>(p);++f.boot_reads;
        return f.boot_available?std::optional{f.boot}:std::nullopt;
    }}};
    c::MaintenanceSession maintenance{{this,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::MaintenanceIntent>{
        auto& f=*static_cast<Fixture*>(p);++f.mode_reads;
        return f.mode_available?std::optional{f.req.intent}:std::nullopt;
    }},{this,[](void* p,c::MaintenanceIntent,std::optional<c::Tick>) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.safety_reads;return f.safe;
    }},storage.port()};
    c::UpdateRequestOwner update{maintenance,platform.port(),{this,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::VerifiedTransfer>{
        auto& f=*static_cast<Fixture*>(p);++f.transfer_reads;
        return f.transfer_available?std::optional{f.transfer}:std::nullopt;
    }}};
    c::UpdateRequestClient api{update.port()};
    void tick(c::Tick t){boot.observed_at=transfer.observed_at=t;}
};
template<class T> concept Port=requires(T&& t){static_cast<T&&>(t).port();};
static_assert(Port<c::BootEvidenceOwner&>&&!Port<c::BootEvidenceOwner>);
static_assert(Port<c::UpdateRequestOwner&>&&!Port<c::UpdateRequestOwner>);
static_assert(!std::is_copy_constructible_v<c::UpdateRequestOwner>);
}
int main(){
    c::BootEvidenceOwner absent;check(!absent.current(0),"unavailable platform");
    c::UpdateRequestClient missing(c::UpdateRequestPort{});check(!missing.submit({},0),"absent service");
    Fixture f;
    check(f.platform.current(0)==f.boot,"current platform");
    f.boot_available=false;check(!f.api.submit(f.req,0),"missing boot");
    f.boot_available=true;f.transfer_available=false;check(!f.api.submit(f.req,0),"missing transfer");
    f.transfer_available=true;f.transfer.integrity=false;check(!f.api.submit(f.req,0),"integrity");
    f.transfer.integrity=true;f.transfer.compatibility=false;check(!f.api.submit(f.req,0),"compatibility");
    f.transfer.compatibility=true;f.transfer.authorization=false;check(!f.api.submit(f.req,0),"authorization");
    f.transfer.authorization=true;f.boot.rollback_eligible=false;check(!f.api.submit(f.req,0),"rollback");
    f.boot.rollback_eligible=true;f.boot.security=c::BootSecurity::unknown;check(!f.api.submit(f.req,0),"unknown security");
    f.boot.security=c::BootSecurity::verified;
    auto wrong=f.req;wrong.image.target=c::BootSlot::a;check(!f.api.submit(wrong,0),"same slot");
    wrong=f.req;wrong.image.digest=digest(1);check(!f.api.submit(wrong,0),"same image");
    wrong=f.req;wrong.image.bytes=0;check(!f.api.submit(wrong,0),"zero length");
    wrong=f.req;wrong.image.layout=0;check(!f.api.submit(wrong,0),"unknown layout");
    wrong=f.req;wrong.rollback.generation=2;check(!f.api.submit(wrong,0),"wrong boot generation");
    wrong=f.req;wrong.image.bytes++;check(!f.api.submit(wrong,0),"transfer identity mismatch");
    check(f.storage.state()==c::LeaseState::idle,"invalid requests no lease");
    f.mode_available=false;check(!f.api.submit(f.req,0),"maintenance intent needed");
    f.mode_available=true;f.safe=false;check(!f.api.submit(f.req,0),"safety needed");
    f.safe=true;auto ticket=f.api.submit(f.req,0);check(ticket.has_value(),"verified native request");
    if(!ticket)return 1;
    check(!f.api.submit(f.req,0),"no parallel request");
    auto b=f.boot_reads,v=f.transfer_reads,m=f.mode_reads,s=f.safety_reads;
    check(f.update.poll(0)==R::held&&f.boot_reads==b+1&&f.transfer_reads==v+1&&f.mode_reads==m+1&&f.safety_reads==s+1,"live provider reads");
    f.tick(1);f.transfer.integrity=false;check(f.update.poll(1)==R::draining,"lost verification drains");
    f.transfer.integrity=true;check(f.update.poll(1)==R::draining,"no revival");
    check(f.update.complete({ticket->sequence+1},true,1)==R::refused,"wrong completion");
    check(f.update.complete(*ticket,false,1)==R::draining,"cleanup required");
    check(f.update.complete(*ticket,true,1)==R::released,"cleanup release");
    check(!f.api.submit(f.req,1),"request replay");
    ++f.req.intent.sequence;ticket=f.api.submit(f.req,1);check(ticket.has_value(),"fresh intent");
    if(!ticket)return 1;
    f.tick(2);f.boot.running.generation=2;check(f.update.poll(2)==R::draining,"changed boot invalidates request");
    check(f.update.complete(*ticket,true,2)==R::released,"changed boot cleanup");
    Fixture g;g.boot.validation=c::BootValidation::pending;
    check(g.platform.current(0).has_value()&&!g.api.submit(g.req,0),"pending boot not confirmed");
    g.boot.validation=c::BootValidation::confirmed;check(g.platform.current(0).has_value(),"pending to confirmed");
    g.boot.validation=c::BootValidation::pending;check(!g.platform.current(0),"validation regression");
    g.boot.running.generation=2;check(!g.platform.current(0),"contradiction terminal");
    Fixture h;check(h.platform.current(0).has_value(),"boot baseline");
    h.boot.running.digest=digest(3);check(!h.platform.current(0),"same generation contradictory identity");
    h.boot.running.generation=2;check(!h.platform.current(0),"identity contradiction terminal");
    Fixture j;j.boot.running.slot=static_cast<c::BootSlot>(255);check(!j.platform.current(0),"invalid slot");
    j.boot.running.slot=c::BootSlot::a;j.boot.running.digest={};check(!j.platform.current(0),"unknown digest");
    j.boot.running.digest=digest(1);j.boot.security=static_cast<c::BootSecurity>(255);check(!j.platform.current(0),"invalid security");
    j.boot.security=c::BootSecurity::verified;j.boot.validation=static_cast<c::BootValidation>(255);check(!j.platform.current(0),"invalid validation");
    Fixture k;k.tick(2);check(k.platform.current(2).has_value(),"valid time");
    check(!k.platform.current(1)&&!k.platform.current(3),"clock regression terminal");
    Fixture l;l.tick(1);check(!l.platform.current(0),"future evidence");
    check(!l.platform.current(2),"stale evidence");
    Fixture z;z.boot.security=c::BootSecurity::failed;check(z.platform.current(0).has_value(),"failure observable");
    z.boot.security=c::BootSecurity::verified;check(!z.platform.current(0),"security failure not overwritten");
    std::printf("THERMION_SOFTWARE_UPDATE_REQUEST %u/%u\n",n-failed,n);
    return failed?1:0;
}
