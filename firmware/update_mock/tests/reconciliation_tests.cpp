#include "update_reconciliation.hpp"
#include <cstdio>
#include <limits>

using namespace thm::update_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){
    ++checks;
    if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr TargetIdentity target{11,12,13,14};
constexpr Digest digest(std::uint8_t b){Digest d{};d[0]=b;return d;}
constexpr Request request{7,{ImageKind::application,target,64,digest(1)}};
constexpr ImageIdentity prior{ImageKind::application,target,32,digest(2)};
constexpr Checkpoint initial{request,prior,Phase::compatible,0};
constexpr RestartContext context{41,request,prior,target,Finding::verified};
constexpr BootObservation candidate{41,request,Finding::verified,request.image};
constexpr BootObservation previous{41,request,Finding::verified,prior};
constexpr auto current=Reconciliation::candidate_running_observed;
constexpr auto old=Reconciliation::prior_running_observed;
bool observed(Reconciliation r){return r==current||r==old;}
}
int main(){
    auto const record=encode_checkpoint(initial);
    check(record.has_value(),"fixture encode");
    if(!record)return 1;
    check(reconcile_restart(*record,*record,context,candidate)==current,"candidate observation");
    check(reconcile_restart(*record,*record,context,previous)==old,"prior observation");
    check(reconcile_restart({},*record,context,candidate)==Reconciliation::record_unavailable,"missing first");
    check(reconcile_restart(*record,{},context,candidate)==Reconciliation::record_unavailable,"missing second");
    check(reconcile_restart({},{},context,candidate)==Reconciliation::record_unavailable,"both missing");
    for(std::size_t n=0;n<record->size();++n){
        auto const torn=std::span<std::uint8_t const>(*record).first(n);
        check(reconcile_restart(torn,*record,context,candidate)==Reconciliation::record_unavailable,"first torn");
        check(reconcile_restart(*record,torn,context,previous)==Reconciliation::record_unavailable,"second torn");
    }
    auto corrupt=*record;corrupt[40]^=1U;
    check(reconcile_restart(corrupt,*record,context,candidate)==Reconciliation::record_unavailable,"first corrupt");
    check(reconcile_restart(*record,corrupt,context,candidate)==Reconciliation::record_unavailable,"second corrupt");
    for(unsigned mode=0;mode<6;++mode){
        auto other=initial;
        switch(mode){
            case 0:other.request.generation=6;break;
            case 1:other.request.generation=8;break;
            case 2:other.request.image.digest[0]=3;break;
            case 3:other.prior.digest[0]=4;break;
            case 4:other.phase=Phase::transfer_observed;other.sequence=1;break;
            case 5:other.phase=Phase::recovery_required;break;
        }
        auto const changed=encode_checkpoint(other);
        check(changed.has_value(),"other valid record");
        if(!changed)continue;
        check(reconcile_restart(*record,*changed,context,candidate)==Reconciliation::record_conflict,"no winner first");
        check(reconcile_restart(*changed,*record,context,previous)==Reconciliation::record_conflict,"no winner second");
    }
    // Equal corrupt bytes must not bypass canonical decoding. Distinct
    // invalid copies and invalid/valid mixes keep unavailable precedence.
    check(reconcile_restart(corrupt,corrupt,context,candidate)==Reconciliation::record_unavailable,
          "equal corrupt records rejected");
    auto corrupt2=*record;corrupt2[41]^=1U;
    check(reconcile_restart(corrupt,corrupt2,context,candidate)==Reconciliation::record_unavailable,
          "distinct corrupt records rejected");
    // Every bit in the canonical record: equal corrupted copies and either
    // ordering of valid/corrupt copies must produce the same old disposition.
    for(std::size_t n=0;n<record->size();++n){
        for(unsigned bit=0;bit<8;++bit){
            auto damaged=*record;damaged[n]^=static_cast<std::uint8_t>(1U<<bit);
            check(reconcile_restart(damaged,damaged,context,candidate)==Reconciliation::record_unavailable,
                  "identical single-bit corruption");
            check(reconcile_restart(damaged,*record,context,candidate)==Reconciliation::record_unavailable,
                  "first single-bit corruption");
            check(reconcile_restart(*record,damaged,context,candidate)==Reconciliation::record_unavailable,
                  "second single-bit corruption");
        }
    }
    for(unsigned mask=0;mask<256;++mask){
        auto c=context;auto boot=candidate;
        if(mask&1U)c.epoch=0;
        if(mask&2U)c.context_evidence=Finding::unknown;
        if(mask&4U)c.expected_request.generation=8;
        if(mask&8U)c.expected_prior.digest[0]=3;
        if(mask&16U)c.current_target.security=15;
        if(mask&32U)boot.finding=Finding::rejected;
        if(mask&64U)boot.epoch=40;
        if(mask&128U)boot.bound.image.digest[0]=9;
        auto const r=reconcile_restart(*record,*record,c,boot);
        auto expected=current;
        if(mask&3U)expected=Reconciliation::context_unverified;
        else if(mask&28U)expected=Reconciliation::historical_identity_mismatch;
        else if(mask&32U)expected=Reconciliation::boot_unverified;
        else if(mask&192U)expected=Reconciliation::boot_scope_mismatch;
        check(r==expected&&observed(r)==(mask==0),"all gates and precedence");
    }
    for(unsigned value=0;value<256;++value){
        auto c=context;auto b=candidate;
        c.context_evidence=static_cast<Finding>(value);
        check(observed(reconcile_restart(*record,*record,c,b))==(c.context_evidence==Finding::verified),"closed context enum");
        c=context;b.finding=static_cast<Finding>(value);
        check(observed(reconcile_restart(*record,*record,c,b))==(b.finding==Finding::verified),"closed boot enum");
    }
    for(unsigned mode=0;mode<7;++mode){
        auto b=candidate;
        switch(mode){
            case 0:b.running.kind=ImageKind::full_image;break;
            case 1:b.running.target.board=21;break;
            case 2:b.running.target.layout=22;break;
            case 3:b.running.target.boot=23;break;
            case 4:b.running.target.security=24;break;
            case 5:b.running.size=63;break;
            case 6:b.running.digest[31]=1;break;
        }
        check(reconcile_restart(*record,*record,context,b)==Reconciliation::running_identity_mismatch,"exact running identity");
    }
    constexpr std::array phases{Phase::compatible,Phase::transfer_observed,Phase::selection_observed,
        Phase::running_observed,Phase::validation_observed,Phase::confirmation_observed,
        Phase::recovery_required,Phase::prior_running_observed};
    // Historical state is not authoritative: fresh running observations
    // remain observations, never confirmation, even after recorded success.
    for(auto phase:phases)for(std::uint64_t seq=0;seq<=5;++seq){
        auto const b=encode_checkpoint({request,prior,phase,seq});
        if(!b)continue;
        check(reconcile_restart(*b,*b,context,candidate)==current,"historical state cannot promote candidate");
        check(reconcile_restart(*b,*b,context,previous)==old,"historical state cannot promote prior");
        auto stale=candidate;stale.epoch=40;
        check(reconcile_restart(*b,*b,context,stale)==Reconciliation::boot_scope_mismatch,"fresh scope still required");
    }
    auto c=context;c.epoch=std::numeric_limits<std::uint64_t>::max();
    auto b=candidate;b.epoch=c.epoch;
    check(reconcile_restart(*record,*record,c,b)==current,"full width epoch");
    std::printf("THERMION_UPDATE_RECONCILIATION_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
