#include "thm/wifi_setup_owner.hpp"
#include "thm/wifi_setup_client.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::candidate;
namespace {
using R=WifiSetupResult;
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
struct Fixture {
    NetworkStatusOwner wifi{20};
    std::optional<WifiProfileRecord> record{WifiProfileRecord{1,10}};
    std::optional<WifiSetupRequest> staged{};
    std::optional<WifiTrialEvidence> evidence{};
    bool allow_start{true},allow_commit{true},stage_ok{true},abort_ok{true},commit_ok{true},apply_commit{true};
    unsigned stages{},commits{},aborts{},commit_checks{};
    bool deny_final{},change_on_final{},lose_trial_on_final{},change_on_commit{};
    bool retired{},retire_on_final{};
    WifiSetupBackend backend(){return {this,
        [](void* p) noexcept{return static_cast<Fixture*>(p)->record;},
        [](void* p,WifiSetupRequest const& r) noexcept{auto& f=*static_cast<Fixture*>(p);++f.stages;f.staged=r;return f.stage_ok;},
        [](void* p) noexcept{return static_cast<Fixture*>(p)->evidence;},
        [](void* p,WifiSetupRequest const& r,WifiProfileRecord old,WifiProfileRecord next) noexcept{
            auto& f=*static_cast<Fixture*>(p);++f.commits;if(f.staged!=r||f.record!=old)return false;
            if(f.apply_commit)f.record=next;
            if(f.commit_ok)f.staged.reset();
            if(f.change_on_commit)(void)f.wifi.submit({{3,1},1,1,LinkPhase::addressed},1);
            return f.commit_ok;},
        [](void* p,WifiSetupRequest const&) noexcept{auto& f=*static_cast<Fixture*>(p);++f.aborts;if(f.abort_ok)f.staged.reset();return f.abort_ok;}};}
    WifiSetupApproval approval(){return {this,[](void* p,WifiSetupAction a,WifiSetupRequest const&,NetworkTick) noexcept{
        auto& f=*static_cast<Fixture*>(p);if(a==WifiSetupAction::start)return f.allow_start;
        ++f.commit_checks;
        if(f.commit_checks==2&&f.change_on_final)(void)f.wifi.submit({{3,1},1,1,LinkPhase::addressed},1);
        if(f.commit_checks==2&&f.lose_trial_on_final)f.evidence.reset();
        if(f.commit_checks==2&&f.retire_on_final)f.retired=true;
        return f.allow_commit&&!(f.commit_checks==2&&f.deny_final);}};}
    WifiSetupOwner owner;
    WifiSetupClient client;
    WifiSetupLossWitness loss(bool report_loss){
        if(!report_loss)return {};
        return {this,[](void* p) noexcept {return static_cast<Fixture*>(p)->retired;}};
    }
    explicit Fixture(NetworkTick age=0,bool report_loss=false):owner(backend(),approval(),wifi.port(),10,age,loss(report_loss)),client(owner.port()){};
    WifiSetupRequest request{1,1,20,10};
    void begin(){check(wifi.submit({{1,1},1,0,LinkPhase::addressed},0),"old link");check(client.start(request,0)==R::testing,"stage");}
    void trial(NetworkTick tick=1){check(wifi.submit({{2,1},1,tick,LinkPhase::addressed},tick),"new link");evidence=WifiTrialEvidence{request,{2,1},tick};}
};
void normal(){
    Fixture f;f.allow_start=false;check(f.client.start(f.request,0)==R::refused&&f.stages==0,"local start gate");f.allow_start=true;
    for(auto r:{WifiSetupRequest{0,1,20,10},WifiSetupRequest{1,0,20,10},WifiSetupRequest{1,1,0,10},WifiSetupRequest{1,1,10,10},WifiSetupRequest{1,1,20,0},WifiSetupRequest{1,1,20,11}})check(f.client.start(r,0)==R::refused,"bad request");
    f.begin();check(f.record==WifiProfileRecord{1,10}&&f.staged==f.request,"old record retained");
    check(f.client.start(f.request,0)==R::refused&&f.stages==1,"no concurrent or replay stage");
    check(f.client.confirm(2,0)==R::refused&&f.client.cancel(2,0)==R::refused,"wrong transaction");
    f.evidence=WifiTrialEvidence{f.request,{1,1},0};check(f.client.confirm(1,0)==R::refused,"old link not trial");
    f.trial();f.allow_commit=false;check(f.client.confirm(1,1)==R::refused&&f.commits==0,"explicit commit gate");f.allow_commit=true;
    auto exact=f.evidence;f.evidence->request.profile=21;check(f.client.confirm(1,1)==R::refused,"wrong profile evidence");f.evidence=exact;
    f.evidence->network.address=2;check(f.client.confirm(1,1)==R::refused,"wrong address");f.evidence=exact;
    f.evidence->observed_at=0;check(f.client.confirm(1,1)==R::refused,"stale trial");f.evidence=exact;
    check(f.client.confirm(1,1)==R::committed&&f.record==WifiProfileRecord{2,20}&&f.commits==1&&!f.staged&&f.owner.committed_identity()==NetworkIdentity{2,1},"exact confirmed commit");
    check(f.client.confirm(1,1)==R::refused&&f.client.start(f.request,1)==R::refused,"commit replay");
    f.request={2,2,30,9};check(f.client.start(f.request,1)==R::testing&&!f.owner.committed_identity(),"new generation consumes prior receipt");
    check(f.client.cancel(2,1)==R::canceled&&f.record==WifiProfileRecord{2,20},"cancel preserves committed record");
    check(f.client.start(f.request,1)==R::refused,"cancel replay");
}
void failures(){
    {Fixture f;f.begin();check(f.client.poll(10)==R::canceled&&f.aborts==1&&f.record==WifiProfileRecord{1,10},"exclusive expiry cleanup");}
    {Fixture f;f.stage_ok=false;check(f.client.start(f.request,0)==R::canceled&&f.aborts==1&&!f.staged,"failed stage cleanup");check(f.client.start(f.request,0)==R::refused,"failed stage consumes identity");}
    {Fixture f;f.begin();f.abort_ok=false;check(f.client.cancel(1,0)==R::unknown&&f.client.poll(0)==R::unknown,"unconfirmed cleanup locks");}
    {Fixture f;f.begin();f.record=WifiProfileRecord{2,99};check(f.client.poll(0)==R::unknown,"unexpected storage mutation");}
    {Fixture f;f.begin();f.trial();f.commit_ok=false;check(f.client.confirm(1,1)==R::unknown&&f.client.start({2,2,30,5},1)==R::unknown,"uncertain applied commit locks");}
    {Fixture f;f.begin();f.trial();f.apply_commit=false;check(f.client.confirm(1,1)==R::unknown&&f.commits==1,"false successful commit readback");}
    {Fixture f;f.begin();f.trial();check(f.client.confirm(1,2)==R::refused&&f.commits==0,"historical trial not fresh");check(f.client.cancel(1,2)==R::canceled,"cleanup after trial failure");}
    {Fixture f;f.begin();check(f.client.poll({})==R::unknown&&f.aborts==1&&f.client.poll(1)==R::unknown,"missing clock cleanup terminal");}
    {Fixture f;f.begin();check(f.client.poll(1)==R::testing&&f.client.poll(0)==R::unknown&&f.aborts==1,"regressed clock cleanup");}
    {Fixture f;f.record=WifiProfileRecord{std::numeric_limits<std::uint64_t>::max(),10};f.request.expected_generation=f.record->generation;check(f.client.start(f.request,0)==R::refused,"generation exhausted");}
    {Fixture f;f.begin();check(f.client.cancel(1,0)==R::canceled,"watermark fixture");f.record=WifiProfileRecord{1,11};check(f.client.start({2,1,30,10},0)==R::unknown,"same generation contradiction");}
    {Fixture f;f.record.reset();check(f.client.start(f.request,0)==R::refused,"storage unavailable");}
    {Fixture f;f.begin();f.trial();f.deny_final=true;check(f.client.confirm(1,1)==R::refused&&f.commits==0,"late local approval loss");check(f.client.cancel(1,1)==R::canceled,"late approval cleanup");}
    {Fixture f;f.begin();f.trial();f.change_on_final=true;check(f.client.confirm(1,1)==R::refused&&f.commits==0,"late link change refuses commit");check(f.client.cancel(1,1)==R::canceled,"late link cleanup");}
    {Fixture f;f.begin();f.trial();f.lose_trial_on_final=true;
     check(f.client.confirm(1,1)==R::refused&&f.commits==0&&f.client.cancel(1,1)==R::canceled,
           "late loss of exact trial refuses write and allows cleanup");}
    {Fixture f;f.begin();f.trial();f.change_on_commit=true;
     check(f.client.confirm(1,1)==R::unknown&&f.record==WifiProfileRecord{2,20}&&
           f.commits==1&&f.aborts==0&&!f.staged&&f.client.poll(1)==R::unknown&&
           f.client.start({2,2,30,5},1)==R::unknown,
           "confirmed profile with changed post-commit link locks without rollback or retry");}
    WifiSetupClient missing({});check(missing.poll(0)==R::refused&&missing.start({},0)==R::refused&&missing.confirm(1,0)==R::refused&&missing.cancel(1,0)==R::refused,"absent port");
}
void asynchronous_trial(){
    {Fixture f(2);f.begin();f.trial(1);
     check(f.client.confirm(1,3)==R::committed&&f.record==WifiProfileRecord{2,20}&&f.commits==1,
           "original event at inclusive explicit age boundary admitted");}
    {Fixture f(2);f.begin();f.trial(1);
     check(f.client.confirm(1,4)==R::refused&&f.commits==0&&f.client.cancel(1,4)==R::canceled,
           "expired attributed trial refuses despite current association");}
    {Fixture f(2);f.begin();f.trial(1);f.evidence->observed_at=2;
     check(f.client.confirm(1,2)==R::refused&&f.commits==0,
           "retimed trial cannot match original live network event");}
    {Fixture f(2);f.begin();f.trial(1);f.evidence->observed_at=3;
     check(f.client.confirm(1,2)==R::refused&&f.commits==0,
           "future event refuses without unsigned age underflow");}
    {Fixture f(11);check(f.client.start(f.request,0)==R::refused&&f.stages==0,
           "trial freshness policy cannot exceed transaction lifetime");}
}
void explicit_loss(){
    {Fixture f(0,true);f.retired=true;
     check(f.client.start(f.request,0)==R::refused&&!f.stages,"retired producer never stages");}
    {Fixture f(0,true);check(f.client.start(f.request,0)==R::testing&&f.client.poll(0)==R::testing&&!f.aborts,
          "missing observation is still pending, not terminal");
     f.retired=true;
     check(f.client.poll(1)==R::canceled&&f.aborts==1&&!f.commits&&f.record==WifiProfileRecord{1,10},
          "sticky loss cancels pending attempt without waiting for expiry");
     check(f.client.confirm(1,1)==R::refused&&f.client.start({2,1,20,10},1)==R::refused&&f.aborts==1,
          "late request and retry cannot revive retired producer");}
    {Fixture f(0,true);f.begin();f.trial();f.retire_on_final=true;
     check(f.client.confirm(1,1)==R::canceled&&f.aborts==1&&!f.commits,
          "loss at final approval prevents persistence even with otherwise matching status");}
    {Fixture f(0,true);f.begin();f.retired=true;f.abort_ok=false;
     check(f.client.poll(1)==R::unknown&&f.client.poll(1)==R::unknown&&f.aborts==1,
          "lost producer with uncertain cleanup locks owner");}
}
static_assert(!std::is_copy_constructible_v<WifiSetupOwner>);
}
int main(){normal();failures();asynchronous_trial();explicit_loss();std::printf("THERMION_SOFTWARE_WIFI_SETUP %u/%u\n",n-failed,n);return failed?1:0;}
