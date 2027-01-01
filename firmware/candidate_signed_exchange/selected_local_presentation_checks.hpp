#pragma once
#include "selected_local_presentation.hpp"
#include "thm/mock_config.hpp"
#include <string_view>

namespace thm::qualification::local_panel_test {
// The real existing MockConfig owner is exercised through an entirely
// synthetic compare-and-replace preference store. No NVS, actuator,
// hardware, credentials, or network provider is involved.
struct Store {
    MockConfigRecord record{mock_config_schema,1,{true,1}};
    ConfigReadStatus read_status{ConfigReadStatus::record};
    ConfigCommit outcome{ConfigCommit::committed};
    bool false_ack{};
    unsigned reads{},commits{};
    ConfigStoragePort port() noexcept {
        return {this,[](void* p) noexcept -> ConfigRead {
            auto& f=*static_cast<Store*>(p);++f.reads;
            if(f.read_status!=ConfigReadStatus::record)return {f.read_status,{}};
            return {ConfigReadStatus::record,f.record};
        },[](void* p,MockConfigRecord const& prior,MockConfigRecord const& next) noexcept {
            auto& f=*static_cast<Store*>(p);++f.commits;
            if(f.record!=prior)return ConfigCommit::not_committed;
            if(f.outcome==ConfigCommit::committed&&!f.false_ack)f.record=next;
            return f.outcome;
        }};
    }
};
inline SelectedLocalPreferencesPort preferences(MockConfig& owner) noexcept {
    return {&owner,[](void* p) noexcept{return static_cast<MockConfig*>(p)->reload();},
        [](void* p,ConfigUpdate const& r) noexcept{return static_cast<MockConfig*>(p)->update(r);}};
}
inline bool field(char const* s,std::string_view expected) noexcept {
    return s&&std::string_view(s)==expected;
}
template<class Check>
void run(Check&& check){
    using P=SelectedLocalPage;using S=SelectedStatus;using C=ConfigStatus;
    constexpr auto observed=S::mock_denial_observed;
    SelectedLocalPanel unconfigured;
    const auto first=unconfigured.screen(observed);
    check(field(first.page,"overview")&&field(first.first,"thermal=mock_denial_observed")&&
          field(first.second,"sensor=unavailable")&&field(first.fourth,"physical=not_verified"),"local overview");
    check(!unconfigured.screen(S::owner_invalid).page&&!unconfigured.screen(S::provider_invalid).page,
          "invalid owner/provider exposes no screen");
    check(field(unconfigured.screen(S::unavailable).first,"thermal=unavailable")&&
          field(unconfigured.screen(S::stale).first,"thermal=stale"),"no fabricated current observation");
    check(!unconfigured.previous()&&unconfigured.page()==P::overview,"lower navigation bound");
    check(unconfigured.next()&&field(unconfigured.screen(observed).page,"identity")&&
          field(unconfigured.screen(observed).second,"device=unknown"),"identity navigation");
    check(unconfigured.next()&&field(unconfigured.screen(S::stale).page,"diagnostics")&&
          field(unconfigured.screen(S::stale).second,"temperature=unavailable"),"diagnostic navigation");
    check(unconfigured.next()&&field(unconfigured.screen(observed).page,"settings")&&
          field(unconfigured.screen(observed).first,"preferences=unavailable"),"settings no fictitious provider");
    check(!unconfigured.next()&&unconfigured.page()==P::settings,"upper navigation bound");
    check(unconfigured.refresh()==C::unavailable&&!unconfigured.confirmed(),"missing provider read");
    check(unconfigured.save({1,{true,2},true})==C::unavailable&&!unconfigured.confirmed(),"missing provider write never attempted");
    check(!unconfigured.open(static_cast<P>(255))&&unconfigured.page()==P::settings,"invalid page refused");
    check(unconfigured.previous()&&unconfigured.page()==P::diagnostics,"back navigation");

    Store store;MockConfig owner(store.port());SelectedLocalPanel panel(preferences(owner));
    check(panel.refresh()==C::unavailable&&store.reads==0,"no background preference read");
    check(panel.open(P::settings)&&panel.refresh()==C::loaded&&panel.confirmed()==store.record,
          "explicit load through actual preference owner");
    check(field(panel.screen(observed).second,"display_preference=enabled_mock")&&
          field(panel.screen(observed).third,"detail=1"),"only confirmed preference values rendered");
    check(panel.save({1,{true,2},false})==C::unauthorized&&store.commits==0&&!panel.confirmed(),
          "unapproved request cannot write");
    check(panel.refresh()==C::loaded&&panel.save({0,{true,2},true})==C::stale_generation&&store.commits==0,
          "stale displayed generation refused");
    check(panel.refresh()==C::loaded&&panel.save({1,{true,4},true})==C::invalid_preferences&&store.commits==0,
          "detail outside existing range refused");
    check(panel.refresh()==C::loaded&&panel.save({1,{false,1},true})==C::invalid_preferences&&store.commits==0,
          "disabled preference requires detail zero");
    check(panel.refresh()==C::loaded&&panel.save({1,{true,1},true})==C::unchanged&&store.commits==0&&
          field(panel.screen(observed).fourth,"persistence=not_requested"),"unchanged does not perform commit");
    check(panel.save({1,{true,3},true})==C::committed&&store.commits==1&&
          store.record==MockConfigRecord{mock_config_schema,2,{true,3}}&&
          panel.confirmed()==store.record&&field(panel.screen(observed).fourth,"persistence=confirmed_mock"),
          "exact committed record and feedback");
    check(panel.previous()&&!panel.confirmed()&&panel.open(P::settings)&&
          panel.save({2,{true,2},true})==C::unavailable&&store.commits==1,"leaving settings discards edit context");
    MockConfig reopened(store.port());SelectedLocalPanel reread(preferences(reopened));
    check(reread.open(P::settings)&&reread.refresh()==C::loaded&&reread.confirmed()==store.record&&
          field(reread.screen(observed).third,"detail=3"),"fixture persistence survives owner recreation");
    store.outcome=ConfigCommit::not_committed;
    check(reread.save({2,{false,0},true})==C::not_committed&&reread.confirmed()==store.record&&store.commits==2&&
          field(reread.screen(observed).fourth,"persistence=not_committed"),"known rejection preserves only verified old value");
    store.outcome=ConfigCommit::unknown;
    check(reread.save({2,{false,0},true})==C::uncertain&&!reread.confirmed()&&store.commits==3&&
          field(reread.screen(observed).third,"detail=unknown")&&
          field(reread.screen(observed).fourth,"persistence=uncertain"),"ambiguous commit hides old value");
    check(reread.save({2,{false,0},true})==C::unavailable&&store.commits==3,"no automatic retry after ambiguity");
    check(reread.refresh()==C::loaded&&reread.confirmed()==store.record,"explicit read after ambiguity");
    store.outcome=ConfigCommit::committed;store.false_ack=true;
    check(reread.save({2,{false,0},true})==C::uncertain&&!reread.confirmed()&&store.commits==4,"false commit acknowledgement refused");
    store.false_ack=false;
    check(reread.refresh()==C::loaded,"reload after false acknowledgement");
    ++store.record.generation;store.record.preferences={true,2};
    check(reread.save({2,{false,0},true})==C::uncertain&&!reread.confirmed()&&store.commits==5,
          "external generation conflict cannot be overwritten");
    check(reread.refresh()==C::loaded&&reread.confirmed()==store.record,"new generation explicitly read");
    check(reread.save({3,{false,0},true})==C::committed&&store.commits==6&&
          field(reread.screen(observed).second,"display_preference=disabled_mock")&&
          field(reread.screen(observed).third,"detail=0"),"passive display preference disabled, no hardware effect");
    store.read_status=ConfigReadStatus::corrupt;
    check(reread.refresh()==C::invalid_record&&!reread.confirmed()&&
          field(reread.screen(observed).third,"detail=unknown"),"corrupt storage removes confirmed value");
    store.read_status=ConfigReadStatus::unavailable;
    check(reread.refresh()==C::unavailable&&!reread.confirmed(),"missing storage removes value");
    store.read_status=ConfigReadStatus::record;
    store.record.generation=UINT64_MAX;
    check(reread.refresh()==C::loaded&&reread.save({UINT64_MAX,{true,1},true})==C::exhausted&&
          !reread.confirmed()&&store.commits==6,"exhausted sequence cannot wrap");
    check(!reread.screen(S::provider_invalid).page,"invalid selected status hides preferences too");

    // Guard against a contradictory adapter outcome even if its record is valid.
    struct BadOwner {
        static ConfigOutcome reload(void*) noexcept{return {C::loaded,false,false,MockConfigRecord{1,1,{true,1}}};}
        static ConfigOutcome update(void*,ConfigUpdate const&) noexcept {
            return {C::committed,true,true,MockConfigRecord{1,2,{true,1}}};
        }
    } bad;
    SelectedLocalPanel malformed({&bad,BadOwner::reload,BadOwner::update});
    check(malformed.open(P::settings)&&malformed.refresh()==C::loaded&&
          malformed.save({1,{true,2},true})==C::uncertain&&!malformed.confirmed(),"contradictory commit cannot publish success");
}
}
