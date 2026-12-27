#include "thm/preference_api_owner.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::candidate;
namespace {
using R=PreferenceResult;using O=PreferenceOrigin;using C=thm::ConfigCommit;using S=thm::ConfigStatus;
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
struct Fixture {
    std::optional<thm::MockConfigRecord> record{thm::MockConfigRecord{1,1,{true,1}}};
    C commit_result{C::committed};bool apply{true},allowed{true},revoke_on_commit{},reenter{},reentry_denied{},mutate_caller{};
    unsigned reads{},writes{},checks{};
    std::optional<O> origin{};std::optional<PreferenceRequest> exact{};
    thm::ConfigStoragePort storage(){return {this,
        [](void* p) noexcept{auto& f=*static_cast<Fixture*>(p);++f.reads;return thm::ConfigRead{f.record?thm::ConfigReadStatus::record:thm::ConfigReadStatus::unavailable,f.record};},
        [](void* p,thm::MockConfigRecord const& old,thm::MockConfigRecord const& next) noexcept{auto& f=*static_cast<Fixture*>(p);++f.writes;
            if(f.revoke_on_commit)f.allowed=false;
            if(f.record!=old)return C::not_committed;
            if(f.apply)f.record=next;
            return f.commit_result;}};}
    thm::MockConfig config{storage()};
    PreferenceApproval approval(){return {this,[](void* p,O o,PreferenceRequest const& r,NetworkTick now) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.checks;
        if(f.reenter)f.reentry_denied=f.api.submit(r,now).result==R::refused;
        if(f.mutate_caller)f.request.preference.detail=3;
        return f.allowed&&f.origin==o&&f.exact==r;}};}
    PreferenceApiOwner owner{config,approval(),5};ApiPreferenceClient api{owner.api_port()};ProvisioningPreferenceClient setup{owner.provisioning_port()};
    PreferenceRequest request{1,1,5,PreferenceOperation::write,{true,2}};
    void approve(O o=O::api){origin=o;exact=request;}
    void load(){check(config.reload().status==S::loaded,"explicit initial load");}
};
void normal(){
    Fixture f;f.approve();check(f.api.submit(f.request,0).result==R::refused&&f.writes==0,"no automatic load");f.load();
    f.allowed=false;auto reply=f.api.submit(f.request,0);check(reply.result==R::refused&&!reply.snapshot&&f.writes==0,"unauthorized redacted");f.allowed=true;
    check(f.setup.submit(f.request,0).result==R::refused,"approval bound to origin");
    auto changed=f.request;changed.preference.detail=3;check(f.api.submit(changed,0).result==R::refused,"approval bound to value");
    reply=f.api.submit(f.request,0);check(reply.result==R::committed&&reply.snapshot&&reply.snapshot->generation==2&&reply.snapshot->preference==DisplayPreference{true,2}&&f.writes==1,"actual config commit");
    check(f.api.submit(f.request,0).result==R::refused&&f.writes==1,"replay");
    f.request={1,1,5,PreferenceOperation::write,{true,3}};f.approve(O::provisioning);check(f.setup.submit(f.request,0).result==R::refused,"stale generation cross origin");
    f.request.expected_generation=2;f.approve(O::provisioning);reply=f.setup.submit(f.request,0);check(reply.result==R::committed&&reply.snapshot&&reply.snapshot->generation==3&&f.writes==2,"separate provisioning port");
    f.request={2,3,5,PreferenceOperation::write,{true,3}};f.approve();reply=f.api.submit(f.request,0);check(reply.result==R::unchanged&&reply.snapshot&&f.writes==2,"no-op confirmed without write");
    f.request={3,0,5,PreferenceOperation::read,{}};f.approve();reply=f.api.submit(f.request,0);check(reply.result==R::observed&&reply.snapshot&&reply.snapshot->generation==3&&f.writes==2,"fresh authorized read");
    check(f.api.submit(f.request,0).result==R::refused,"read replay");
    f.request.sequence=4;f.approve();f.reenter=true;check(f.api.submit(f.request,0).result==R::observed&&f.reentry_denied,"reentry refused");f.reenter=false;
    f.request={5,3,5,PreferenceOperation::write,{false,1}};f.approve();check(f.api.submit(f.request,0).result==R::refused,"invalid disabled detail");
    f.request.preference={true,4};f.approve();check(f.api.submit(f.request,0).result==R::refused,"detail bound");
    f.request.preference={false,0};f.request.operation=static_cast<PreferenceOperation>(255);f.approve();check(f.api.submit(f.request,0).result==R::refused,"invalid operation");
    f.request.operation=PreferenceOperation::read;f.approve();check(f.api.submit(f.request,0).result==R::refused,"noncanonical read");
    f.request={5,0,6,PreferenceOperation::read,{}};f.approve();check(f.api.submit(f.request,0).result==R::refused,"excessive TTL");
    f.request.expiry=5;f.approve();check(f.api.submit(f.request,5).result==R::refused,"exclusive expiry");
    check(f.api.submit(f.request,4).result==R::refused&&f.api.submit(f.request,6).result==R::refused,"regressed time terminal");
}
void failures(){
    {Fixture f;f.load();f.approve();f.commit_result=C::not_committed;f.apply=false;auto r=f.api.submit(f.request,0);check(r.result==R::not_committed&&r.snapshot&&r.snapshot->generation==1&&f.writes==1,"confirmed not committed");check(f.api.submit(f.request,0).result==R::refused,"failed write consumed");}
    {Fixture f;f.load();f.approve();f.commit_result=C::unknown;auto r=f.api.submit(f.request,0);check(r.result==R::unknown&&!r.snapshot&&!f.config.view(),"uncertain applied write");f.request={2,2,5,PreferenceOperation::write,{true,3}};f.approve();check(f.api.submit(f.request,0).result==R::refused&&f.writes==1,"no automatic retry");f.load();check(f.api.submit(f.request,0).result==R::unknown&&f.writes==2,"explicit recovery before fresh operation");}
    {Fixture f;f.load();f.approve();f.apply=false;auto r=f.api.submit(f.request,0);check(r.result==R::unknown&&!r.snapshot&&!f.config.view(),"contradictory success");}
    {Fixture f;f.load();f.request={1,0,5,PreferenceOperation::read,{}};f.approve();f.record->preferences.detail_level=3;auto r=f.api.submit(f.request,0);check(r.result==R::unknown&&!r.snapshot&&f.writes==0,"stale cached read");check(f.config.reload().status==S::invalid_record,"same generation contradiction");}
    {Fixture f;f.load();f.approve();f.revoke_on_commit=true;auto r=f.api.submit(f.request,0);check(r.result==R::redacted&&!r.snapshot&&f.record->generation==2,"late revocation redacts committed outcome");f.allowed=true;check(f.api.submit(f.request,0).result==R::refused&&f.writes==1,"no retry after redaction");}
    {Fixture f;f.record->generation=std::numeric_limits<std::uint64_t>::max();f.load();f.request.expected_generation=f.record->generation;f.approve();check(f.api.submit(f.request,0).result==R::refused&&f.writes==0,"generation exhausted");}
    {Fixture f;f.load();f.approve();check(f.api.submit(f.request,{}).result==R::refused&&f.api.submit(f.request,0).result==R::refused,"missing clock terminal");}
    {Fixture f;f.load();f.approve();f.mutate_caller=true;auto r=f.api.submit(f.request,0);check(r.result==R::committed&&r.snapshot&&r.snapshot->preference.detail==2&&f.request.preference.detail==3,"request copied before approval callback");}
    {Fixture f;f.load();PreferenceApiOwner missing(f.config,{},5);ApiPreferenceClient api(missing.api_port());check(api.submit(f.request,0).result==R::refused&&f.writes==0,"missing approval");}
    {Fixture f;f.load();f.approve();PreferenceApiOwner zero(f.config,f.approval(),0);ApiPreferenceClient api(zero.api_port());check(api.submit(f.request,0).result==R::refused&&f.writes==0,"zero TTL");}
    ApiPreferenceClient api({});ProvisioningPreferenceClient setup({});check(api.submit({},0).result==R::refused&&setup.submit({},0).result==R::refused,"absent ports");
}
static_assert(!std::is_copy_constructible_v<PreferenceApiOwner>);
}
int main(){normal();failures();std::printf("THERMION_SOFTWARE_CONFIG_API %u/%u\n",n-failed,n);return failed?1:0;}
