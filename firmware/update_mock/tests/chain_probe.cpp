#include "update_maintenance.hpp"
#include "update_reconciliation.hpp"
#include <charconv>
#include <cstdio>
#include <string_view>

using namespace thm::update_mock;
namespace {
// Independently fixed expectations for the original 80-byte synthetic image.
// Not a trusted interface: argv is deliberately untrusted fixture data.
constexpr TargetIdentity target{11,12,13,14};
constexpr Digest expected_digest{0x95,0x7b,0x52,0xb5,0xe1,0x82,0x48,0x5d,
    0x0e,0xde,0x2e,0x86,0x00,0x9a,0x57,0x52,0xf8,0x87,0xfe,0xf6,0xec,0x1a,
    0x81,0xe9,0x47,0x3f,0x52,0xad,0xcd,0x8a,0xd7,0xd7};
constexpr Request expected{7,{ImageKind::application,target,80,expected_digest}};
constexpr Digest prior_digest(){Digest d{};d[0]=2;return d;}
constexpr ImageIdentity prior{ImageKind::application,target,32,prior_digest()};
constexpr std::array kinds{EventKind::transfer,EventKind::selection,EventKind::running,
    EventKind::validation,EventKind::confirmation};
bool number(std::string_view s,std::uint64_t& v){
    if(s.empty()||s.front()=='0')return false;
    auto const end=s.data()+s.size();
    auto const p=std::from_chars(s.data(),end,v);
    return p.ec==std::errc{}&&p.ptr==end&&v!=0;
}
int nibble(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    return -1;
}
bool digest(std::string_view s,Digest& d){
    if(s.size()!=d.size()*2)return false;
    for(std::size_t n=0;n<d.size();++n){
        auto const a=nibble(s[2*n]),b=nibble(s[2*n+1]);
        if(a<0||b<0)return false;
        d[n]=static_cast<std::uint8_t>(16*a+b);
    }
    return true;
}
int report(char const* status,int code){
    std::printf("{\"scope\":\"CROSS_LANGUAGE_TEST_ONLY\",\"status\":\"%s\",\"write_authorized\":false}\n",status);
    return code;
}
}
int main(int argc,char** argv){
    if(argc!=5)return report("invalid_input",1);
    Request r{0,{ImageKind::application,target,0,{}}};
    if(!number(argv[1],r.generation)||!number(argv[2],r.image.size)||!digest(argv[3],r.image.digest))
        return report("invalid_input",1);
    std::string_view const scenario(argv[4]);
    bool const interrupted=scenario=="interrupt";
    bool const conflict=scenario=="conflict";
    if(scenario!="normal"&&scenario!="stale"&&scenario!="expired"&&
       scenario!="revoked"&&!interrupted&&!conflict)return report("invalid_input",1);
    // Separate predetermined fixture scope prevents an equally well signed
    // but different byte stream from silently defining its own expectation.
    if(r!=expected)return report("identity_mismatch",1);
    MaintenanceScope const scope{expected,41,51};
    MaintenanceContext maintenance{scope,10,6,Finding::verified};
    MaintenanceEvidence const e{scope,9,11,Finding::verified};
    MaintenanceInputs inputs{e,e,e,e,e};
    if(scenario=="stale")maintenance.generation_floor=7;
    if(scenario=="expired")maintenance.now=11;
    if(assess_maintenance(maintenance,inputs)!=MaintenanceResult::fixture_conditions_observed)
        return report("maintenance_rejected",1);
    Context const context{target,ImageKind::application,128,Finding::verified};
    // Test harness observations only: argv does not attest cryptography.
    Observation const observation{Finding::verified,r};
    PriorObservation const old{r,Finding::verified,prior};
    Lifecycle lifecycle;
    if(lifecycle.begin(r,context,observation,observation,old)!=Result::observed)
        return report("lifecycle_rejected",1);
    for(std::size_t n=0;n<kinds.size();++n){
        if(n==2&&scenario=="revoked")inputs.heat_revoked.finding=Finding::rejected;
        if(n==2&&interrupted){lifecycle.interrupt();break;}
        if(assess_maintenance(maintenance,inputs)!=MaintenanceResult::fixture_conditions_observed){
            lifecycle.interrupt();break;
        }
        Event event{r,n+1,kinds[n],Finding::verified,{}};
        if(event.kind==EventKind::running)event.running=r.image;
        if(lifecycle.record(event)!=Result::observed)return report("lifecycle_rejected",1);
    }
    auto const v=lifecycle.view();
    bool const recovering=interrupted||scenario=="revoked";
    if(v.phase!=(recovering?Phase::recovery_required:Phase::confirmation_observed))
        return report("unexpected_phase",1);
    auto const checkpoint=encode_checkpoint({r,prior,v.phase,v.last_sequence});
    if(!checkpoint||inspect_restart(*checkpoint)!=RestartDisposition::fresh_reconciliation_required)
        return report("checkpoint_rejected",1);
    RestartContext const restart{42,r,prior,target,Finding::verified};
    BootObservation const boot{42,r,Finding::verified,recovering?prior:r.image};
    auto const other=conflict?encode_checkpoint({r,prior,Phase::compatible,0}):checkpoint;
    if(!other)return report("checkpoint_rejected",1);
    auto const result=reconcile_restart(*checkpoint,*other,restart,boot);
    if(conflict)return result==Reconciliation::record_conflict?report("record_conflict",0):
        report("unexpected_reconciliation",1);
    if(result!=(recovering?Reconciliation::prior_running_observed:Reconciliation::candidate_running_observed))
        return report("unexpected_reconciliation",1);
    return report(recovering?"prior_running_observed":"candidate_running_observed",0);
}
