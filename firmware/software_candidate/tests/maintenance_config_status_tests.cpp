#include "thm/boot_evidence_owner.hpp"
#include "thm/maintenance_config_owner.hpp"
#include "thm/configured_update_owner.hpp"
#include "thm/maintenance_status_reader.hpp"
#include "thm/update_request_owner.hpp"
#include "thm/update_request_client.hpp"
#include "thm/flash_lease_owner.hpp"
#include "thm/flash_completion_witness.hpp"
#include <cstdio>
#include <type_traits>
#include <limits>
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
    c::FlashCompletionWitness witness{storage};
    unsigned revoke_at_transfer_read{};
    c::BootEvidenceOwner platform{{this,[](void* p) noexcept -> std::optional<c::BootEvidence>{
        auto& f=*static_cast<Fixture*>(p);++f.boot_reads;
        return f.boot_available?std::optional{f.boot}:std::nullopt;
    }}};
    c::MaintenanceSession maintenance{{this,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::MaintenanceIntent>{
        auto& f=*static_cast<Fixture*>(p);++f.mode_reads;
        return f.mode_available?std::optional{f.req.intent}:std::nullopt;
    }},{this,[](void* p,c::MaintenanceIntent,std::optional<c::Tick>) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.safety_reads;return f.safe;
    }},witness.port()};
    c::UpdateRequestOwner update{maintenance,platform.port(),{this,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::VerifiedTransfer>{
        auto& f=*static_cast<Fixture*>(p);++f.transfer_reads;
        return f.transfer_available&&(!f.revoke_at_transfer_read||f.transfer_reads<f.revoke_at_transfer_read)?std::optional{f.transfer}:std::nullopt;
    }}};
    c::MaintenanceConfigRecord record{3,1,42};
    bool config_available{true},write_applied{true};
    c::MigrationCommit write_result{c::MigrationCommit::committed};
    unsigned writes{},config_reads{};
    c::MaintenanceConfigOwner config{{this,[](void* p) noexcept -> std::optional<c::MaintenanceConfigRecord>{
        auto& f=*static_cast<Fixture*>(p);++f.config_reads;
        return f.config_available?std::optional{f.record}:std::nullopt;
    },[](void* p,c::MaintenanceConfigRecord old,c::MaintenanceConfigRecord next) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.writes;
        if(f.record!=old)return c::MigrationCommit::refused;
        if(f.write_applied)f.record=next;
        return f.write_result;
    }},{req.image,req.rollback,{1,2},{1,2},2}};
    std::optional<c::SelectionEvidence> selection{};
    unsigned selection_reads{};
    c::ConfiguredUpdateOwner configured{update,config.port(),platform.port(),{this,[](void* p) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.selection_reads;return f.selection;
    }},witness.evidence()};
    c::UpdateRequestClient client{configured.request_port()};
    c::MaintenanceStatusReader diagnostics{configured.status_port()};
    void tick(c::Tick t){boot.observed_at=transfer.observed_at=t;}
};
template<class T> concept StatusPort=requires(T&& t){static_cast<T&&>(t).status_port();};
static_assert(StatusPort<c::ConfiguredUpdateOwner&>&&!StatusPort<c::ConfiguredUpdateOwner>);
static_assert(!std::is_copy_constructible_v<c::MaintenanceConfigOwner>);
static_assert(!std::is_copy_constructible_v<c::ConfiguredUpdateOwner>);
}
int main(){
    using M=c::MigrationCommit;using P=c::MaintenancePhase;
    Fixture f;
    check(!f.client.submit(f.req,0),"unloaded config refuses");
    check(f.config.reload(0),"load old schema");
    check(!f.client.submit(f.req,0),"migration needed");
    check(f.config.migrate(3,false,0)==M::refused&&f.writes==0,"authorization");
    check(f.config.migrate(2,true,0)==M::refused&&f.writes==0,"wrong generation");
    check(f.config.migrate(3,true,0)==M::committed&&f.record==c::MaintenanceConfigRecord{4,2,42},"readback and preserved preference");
    check(!f.client.submit(f.req,0),"old config generation");
    f.req.intent.config_generation=4;
    auto wrong=f.req;wrong.image.layout=5;check(!f.client.submit(wrong,0),"wrong plan");
    auto t=f.client.submit(f.req,0);check(t.has_value(),"actual configured request");
    if(!t)return 1;
    auto s=f.diagnostics.observe(0);
    check(s.phase==P::admitted_verified_transfer&&s.ticket==t&&!s.running,"admission not boot");
    auto reads=f.boot_reads+f.transfer_reads+f.config_reads+f.mode_reads+f.safety_reads;
    check(f.diagnostics.observe(0).phase==P::admitted_verified_transfer&&reads==f.boot_reads+f.transfer_reads+f.config_reads+f.mode_reads+f.safety_reads,"passive diagnostics");
    check(f.diagnostics.observe(1).phase==P::unknown,"no stale status promotion");
    check(f.config.migrate(4,true,0)==M::refused,"no repeated migration");
    f.tick(1);
    check(f.configured.complete(*t,true,1)==R::released,"lease released");
    check(f.diagnostics.observe(1).phase==P::lease_released&&!f.diagnostics.observe(1).running,"release not selection");
    check(f.configured.observe(1).phase==P::lease_released,"missing selection");
    f.selection=c::SelectionEvidence{{t->sequence+1},f.req.image,1};
    check(f.configured.observe(1).phase==P::lease_released,"wrong ticket selection");
    f.selection=c::SelectionEvidence{*t,f.req.image,0};
    check(f.configured.observe(1).phase==P::lease_released,"stale selection");
    f.selection=c::SelectionEvidence{*t,f.req.image,1};
    check(f.configured.observe(1).phase==P::selected,"explicit selection only");
    check(f.configured.observe(1).phase==P::unknown,"old running identity not new boot");
    f.tick(2);f.boot.running={2,c::BootSlot::b,digest(2)};f.boot.validation=c::BootValidation::pending;
    check(f.configured.observe(2).phase==P::running_pending,"running not confirmed");
    f.boot.validation=c::BootValidation::confirmed;
    check(f.configured.observe(2).phase==P::confirmed&&f.diagnostics.observe(2).running==f.boot.running,"explicit confirmation");
    // A refused request at a later tick cannot refresh an earlier status.
    f.tick(3);
    check(!f.client.submit(f.req,3)&&f.diagnostics.observe(3).phase==P::unknown,"refused request does not restamp confirmation");
    check(f.configured.poll(3)==R::refused&&f.diagnostics.observe(3).phase==P::unknown,"inactive poll does not restamp confirmation");
    f.config_available=false;
    check(f.configured.observe(3).phase==P::unknown,"config lost blocks confirmation");
    f.config_available=true;check(f.config.reload(3),"explicit reload");
    f.tick(4);f.boot.running={3,c::BootSlot::a,digest(1)};
    check(f.configured.observe(4).phase==P::rolled_back,"observed rollback");
    check(!f.client.submit(f.req,4),"single transaction history retained");
    Fixture g;check(g.config.reload(0),"load uncertain fixture");
    g.write_result=M::uncertain;
    check(g.config.migrate(3,true,0)==M::uncertain&&g.record.generation==4,"uncertain applied");
    g.req.intent.config_generation=4;
    check(!g.client.submit(g.req,0),"uncertain denies admission");
    check(g.config.migrate(4,true,0)==M::refused&&g.writes==1,"no implicit retry");
    check(g.config.reload(0)&&g.config.port().compatible(g.req,0),"explicit recovery");
    auto u=g.client.submit(g.req,0);check(u.has_value(),"recovered lease");
    if(!u)return 1;
    g.record.preference=99;
    check(g.configured.poll(0)==R::draining,"contradictory config drains");
    check(g.diagnostics.observe(0).phase==P::draining,"draining observed");
    check(!g.config.reload(0),"same generation contradiction");
    check(g.configured.complete(*u,true,0)==R::released,"cleanup after drain");
    g.selection=c::SelectionEvidence{*u,g.req.image,0};
    check(g.configured.observe(0).phase==P::drained_released,"drained cleanup remains distinct from normal release");
    Fixture h;check(h.config.reload(0),"readback fixture");
    h.write_applied=false;
    check(h.config.migrate(3,true,0)==M::uncertain,"false commit readback");
    check(h.config.migrate(3,true,0)==M::refused&&h.writes==1,"explicit reload needed");
    Fixture j;j.record.schema=2;
    check(j.config.reload(0),"compatible initial record");
    auto v=j.client.submit(j.req,0);check(v.has_value(),"lease");
    check(j.configured.poll({})==R::refused&&j.storage.state()==c::LeaseState::terminal,"invalid clock terminal");
    check(j.diagnostics.observe(0).phase==P::unknown,"terminal no stale status");
    c::MaintenanceConfigOwner absent({},{});check(!absent.reload(0),"missing storage");
    c::MaintenanceStatusReader missing(c::MaintenanceStatusPort{});check(missing.observe(0).phase==P::unknown,"missing status");
    Fixture k;k.record.schema=3;check(!k.config.reload(0),"unreadable schema");
    Fixture l;check(l.config.reload(0),"watermark");
    --l.record.generation;check(!l.config.reload(0),"rollback generation");
    Fixture boundary;
    c::MaintenanceConfigStorage store{&boundary,[](void* p) noexcept -> std::optional<c::MaintenanceConfigRecord>{
        return static_cast<Fixture*>(p)->record;
    },[](void* p,c::MaintenanceConfigRecord old,c::MaintenanceConfigRecord next) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.writes;
        if(f.record!=old)return M::refused;
        f.record=next;return M::committed;
    }};
    c::MaintenanceConfigOwner incompatible(store,{boundary.req.image,boundary.req.rollback,{1,2},{1,1},2});
    check(incompatible.reload(0)&&incompatible.migrate(3,true,0)==M::refused&&boundary.writes==0,"rollback reader cannot read target schema");
    boundary.record.generation=std::numeric_limits<std::uint64_t>::max();
    c::MaintenanceConfigOwner exhausted(store,{boundary.req.image,boundary.req.rollback,{1,2},{1,2},2});
    check(exhausted.reload(0)&&exhausted.migrate(boundary.record.generation,true,0)==M::refused&&boundary.writes==0,"generation exhaustion");
    Fixture late;late.record.schema=2;
    check(late.config.reload(0),"late revocation fixture");
    auto late_ticket=late.client.submit(late.req,0);
    check(late_ticket.has_value(),"late revocation admitted");
    if(!late_ticket)return 1;
    late.revoke_at_transfer_read=late.transfer_reads+2;
    check(late.configured.complete(*late_ticket,true,0)==R::released,"late revocation cleanup");
    auto receipt=late.witness.evidence().current();
    check(receipt&&receipt->ticket==late_ticket&&receipt->disposition==c::CompletionDisposition::drained_release,
        "exact storage receipt captures nested revocation");
    late.selection=c::SelectionEvidence{*late_ticket,late.req.image,0};
    check(late.configured.observe(0).phase==P::drained_released,"late revocation cannot imply selection");
    c::FlashLeaseOwner bare;
    c::FlashCompletionWitness proof(bare);auto port=proof.port();
    auto exp=port.acquire(1,0);
    check(exp.has_value(),"expiry witness acquire");
    if(!exp)return 1;
    check(port.complete(*exp,true,1)==R::released,"expiry cleanup");
    receipt=proof.evidence().current();
    check(receipt&&receipt->disposition==c::CompletionDisposition::drained_release,"expiry at completion");
    check(port.complete(*exp,true,1)==R::refused&&!proof.evidence().current(),"old receipt cleared on rejected completion");
    Fixture unproven;unproven.record.schema=2;
    check(unproven.config.reload(0),"missing receipt fixture");
    c::ConfiguredUpdateOwner no_receipt(unproven.update,unproven.config.port(),unproven.platform.port(),{});
    auto missing_ticket=no_receipt.request(unproven.req,0);
    check(missing_ticket.has_value(),"missing receipt lease");
    if(!missing_ticket)return 1;
    check(no_receipt.complete(*missing_ticket,true,0)==R::released,"unproven cleanup");
    check(no_receipt.observe(0).phase==P::unknown,"missing receipt cannot imply clean or drained");
    ++unproven.req.intent.sequence;
    check(!no_receipt.request(unproven.req,0)&&unproven.storage.state()==c::LeaseState::idle,"unknown release history blocks automatic replacement");
    // The status consumer must itself reject bad evidence, even if its
    // borrowed port does not validate the SDK sample as BootEvidenceOwner does.
    Fixture raw;raw.record.schema=2;
    check(raw.config.reload(0),"raw boot port fixture");
    c::ConfiguredUpdateOwner direct(raw.update,raw.config.port(),
        {&raw,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::BootEvidence>{
            return static_cast<Fixture*>(p)->boot;
        }},
        {&raw,[](void* p) noexcept{return static_cast<Fixture*>(p)->selection;}},raw.witness.evidence());
    auto raw_ticket=direct.request(raw.req,0);
    if(!raw_ticket){check(false,"raw boot lease");return 1;}
    check(direct.complete(*raw_ticket,true,0)==R::released,"raw boot release");
    raw.selection=c::SelectionEvidence{*raw_ticket,raw.req.image,0};
    check(direct.observe(0).phase==P::selected,"raw boot selection");
    raw.boot.running={2,c::BootSlot::b,digest(2)};
    check(direct.observe(1).phase==P::unknown&&!direct.observe(1).running,"stale candidate cannot confirm");
    raw.boot.observed_at=2;
    check(direct.observe(1).phase==P::unknown&&!direct.observe(1).running,"future candidate cannot confirm");
    raw.boot.observed_at=1;raw.boot.validation=static_cast<c::BootValidation>(255);
    check(direct.observe(1).phase==P::unknown&&!direct.observe(1).running,"invalid validation cannot mark candidate seen");
    raw.boot.running={3,c::BootSlot::a,digest(1)};raw.boot.validation=c::BootValidation::confirmed;
    check(direct.observe(1).phase==P::unknown,"invalid candidate evidence cannot establish rollback history");
    raw.boot.running={4,c::BootSlot::b,digest(2)};raw.boot.observed_at=2;
    check(direct.observe(2).phase==P::confirmed,"fresh valid candidate can confirm");
    raw.boot.running={5,c::BootSlot::a,digest(1)};raw.boot.observed_at=3;
    check(direct.observe(3).phase==P::rolled_back,"fresh valid rollback");
    raw.boot.running={4,c::BootSlot::b,digest(2)};raw.boot.observed_at=4;
    check(direct.observe(4).phase==P::unknown&&!direct.observe(4).running,
          "older generation cannot revive confirmed candidate after rollback");
    raw.boot.running={5,c::BootSlot::a,digest(1)};
    check(direct.observe(4).phase==P::rolled_back,"valid current evidence recovers without lowering watermark");
    raw.boot.running={5,c::BootSlot::b,digest(2)};
    check(direct.observe(4).phase==P::unknown&&!direct.observe(4).running,
          "same generation contradictory identity quarantines direct port");
    raw.boot.running={6,c::BootSlot::a,digest(1)};raw.boot.observed_at=5;
    check(direct.observe(5).phase==P::unknown&&!direct.observe(5).running,
          "new generation cannot clear contradiction in this transaction");
    for(unsigned kind=0;kind<2;++kind){
        Fixture x;x.record.schema=2;
        check(x.config.reload(0),"direct boot continuity fixture");
        c::ConfiguredUpdateOwner owner(x.update,x.config.port(),
            {&x,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::BootEvidence>{
                auto& f=*static_cast<Fixture*>(p);return f.boot_available?std::optional{f.boot}:std::nullopt;
            }},
            {&x,[](void* p) noexcept{return static_cast<Fixture*>(p)->selection;}},x.witness.evidence());
        auto ticket=owner.request(x.req,0);
        if(!ticket){check(false,"continuity lease");return 1;}
        check(owner.complete(*ticket,true,0)==R::released,"continuity release");
        x.selection=c::SelectionEvidence{*ticket,x.req.image,0};
        check(owner.observe(0).phase==P::selected,"continuity selection");
        x.boot.running={2,c::BootSlot::b,digest(2)};x.boot.observed_at=1;
        if(kind==0)x.boot.security=c::BootSecurity::failed;
        check(owner.observe(1).phase==(kind==0?P::unknown:P::confirmed),"negative security or confirmed boot");
        x.boot_available=false;
        check(owner.observe(2).phase==P::unknown,"missing sample does not clear watermark");
        x.boot_available=true;x.boot.observed_at=3;
        if(kind==0)x.boot.security=c::BootSecurity::verified;
        else x.boot.validation=c::BootValidation::pending;
        check(owner.observe(3).phase==P::unknown&&!owner.observe(3).running,
              "same generation security or validation contradiction cannot revive");
        x.boot.running={3,c::BootSlot::a,digest(1)};x.boot.observed_at=4;
        x.boot.validation=c::BootValidation::confirmed;
        check(owner.observe(4).phase==P::unknown,"contradiction terminal after later boot");
    }
    std::printf("THERMION_SOFTWARE_CONFIG_STATUS %u/%u\n",n-failed,n);
    return failed?1:0;
}
