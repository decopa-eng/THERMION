#pragma once
#include "selected_application.hpp"
#include "printer_advisory_presentation.hpp"
#include <string_view>

namespace thm::qualification::connectivity_test {
template<class Check> void run(Check&& check){
    using D=AdvisoryDisplayState;using S=SelectedStatus;
    const auto eq=[](char const* v,std::string_view expected){return v&&std::string_view(v)==expected;};
    for(auto s:{S::mock_denial_observed,S::unavailable,S::stale}){
        const auto v=selected_application_view(s).connectivity;
        check(eq(v.wifi,"unconfigured")&&eq(v.transport,"unavailable")&&eq(v.api,"unavailable")&&
            eq(v.trust,"not_admitted")&&eq(v.printer,"unconfigured")&&eq(v.advisory,"unavailable"),
            "selected readiness has no connection or provider admission");
    }
    for(auto s:{S::owner_invalid,S::provider_invalid,static_cast<S>(255)}){
        const auto v=selected_application_view(s).connectivity;
        check(!v.wifi&&!v.transport&&!v.api&&!v.trust&&!v.printer&&!v.advisory,
              "invalid owner status cannot publish connectivity");
    }
    constexpr pa::AdvisoryConfig cfg{{pa::PrinterProvider::klipper,11,22},true,true,false,100,0,0};
    constexpr SessionToken token{TransportLane::http,{2,1},1,1};
    NativeAdvisory sample{token.network,token.lane,
        {pa::PrinterSession{cfg.source,2,1},110,
         pa::AdvisoryField<pa::PrinterActivity>{105,pa::PrinterActivity::printing},
         pa::AdvisoryField<std::uint16_t>{100,500},{}},{1,1,0}};
    const auto render=[&](NativeAdvisory const& v,std::optional<NetworkTick> now=120){
        return synthetic_moonraker_presentation(v,cfg,token,now);
    };
    const auto current=render(sample);
    check(current.state==D::current&&current.fixture_identity==cfg.source&&
          current.activity.state==D::current&&current.activity.value==pa::PrinterActivity::printing&&
          current.activity.age_us==15&&current.progress_permille.state==D::current&&
          current.progress_permille.value==500&&current.progress_permille.age_us==20&&
          current.chamber==D::unsupported,"identity, local receipt age, permille units and unsupported chamber");
    auto changed=sample;changed.observation.progress_permille->value=0;
    check(render(changed).progress_permille.value==0,"explicit zero progress is not unknown");
    changed=sample;changed.observation.progress_permille->value.reset();
    check(render(changed).progress_permille.state==D::unknown&&!render(changed).progress_permille.value,
          "explicit unknown progress not zero");
    changed=sample;changed.observation.progress_permille.reset();changed.revisions.progress=0;
    check(render(changed).progress_permille.state==D::unavailable&&!render(changed).progress_permille.value,
          "absent progress not zero or idle");
    changed=sample;changed.observation.evaluated_at=200;
    check(render(changed,205).progress_permille.state==D::stale&&!render(changed,205).progress_permille.value&&
          render(changed,205).activity.state==D::current,"independent field age");
    check(render(sample,211).state==D::stale&&!render(sample,211).fixture_identity,
          "stale snapshot cannot present previous identity or values");
    check(render(sample,100).state==D::invalid&&!render(sample,100).fixture_identity,"future evaluation refused");
    check(render(sample,std::nullopt).state==D::unavailable&&!render(sample,std::nullopt).fixture_identity,
          "missing local time unavailable");
    check(render(NativeAdvisory{}).state==D::unavailable&&!render(NativeAdvisory{}).fixture_identity,
          "retired provider removes data and identity");
    changed=sample;changed.network=NetworkIdentity{3,1};
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"foreign network identity refused");
    changed=sample;changed.observation.identity->session=2;
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"foreign session refused");
    changed=sample;changed.observation.identity->source.model=12;
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"foreign model refused");
    changed=sample;changed.lane=TransportLane::mqtt;
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"foreign lane refused");
    changed=sample;changed.observation.progress_permille->value=1001;
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"out of range progress refused");
    changed=sample;changed.observation.activity->value=static_cast<pa::PrinterActivity>(255);
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"invalid activity refused");
    changed=sample;changed.observation.activity->observed_at=111;
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"future field refused");
    changed=sample;changed.revisions.progress=0;
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"unwitnessed revision refused");
    changed=sample;changed.observation.chamber_milli_c=pa::AdvisoryField<std::int32_t>{100,123};
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,"unsupported chamber data refused");
    changed=sample;changed.observation.activity.reset();
    check(render(changed).state==D::invalid&&!render(changed).fixture_identity,
          "missing activity with orphan revision refused");
    changed=sample;changed.observation.progress_permille.reset();
    check(render(changed).state==D::invalid&&!render(changed).progress_permille.value,
          "missing progress with orphan revision refused");
    changed=sample;changed.observation.activity.reset();changed.revisions.activity=0;
    check(render(changed).state==D::current&&render(changed).activity.state==D::unavailable,
          "missing activity with zero revision remains unavailable");
    changed=sample;changed.observation.activity->observed_at=111;
    check(render(changed,211).state==D::invalid&&!render(changed,211).fixture_identity,
          "expired snapshot cannot mask contradictory field time");
    changed=sample;changed.observation.progress_permille->value=1001;
    check(render(changed,211).state==D::invalid&&!render(changed,211).progress_permille.value,
          "expired snapshot cannot mask out-of-domain value");
    changed=sample;changed.observation.progress_permille.reset();
    check(render(changed,211).state==D::invalid&&!render(changed,211).fixture_identity,
          "expired snapshot cannot mask orphan revision");
    auto foreign=cfg;foreign.source.provider=pa::PrinterProvider::prusa;
    check(synthetic_moonraker_presentation(sample,foreign,token,120).state==D::invalid,
          "unselected provider refused");
}
}
