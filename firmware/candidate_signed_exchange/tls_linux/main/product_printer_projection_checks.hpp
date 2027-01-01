#pragma once
#include "product_printer_presentation.hpp"
namespace thm::qualification::printer_projection_checks {
// Same implementation as SDK fixture; deterministic isolated checks for
// defensive presentation validation, not additional transport witnesses.
template<class Check> void run(Check check){
    using D=AdvisoryDisplayState;
    using A=pa::PrinterActivity;
    constexpr pa::AdvisoryConfig cfg{{pa::PrinterProvider::bambu,1,2},true,true,false,100,0,0};
    constexpr SessionToken token{TransportLane::mqtt,{1,1},1,1};
    constexpr NativeAdvisory known{token.network,token.lane,
        {pa::PrinterSession{cfg.source,1,1},50,pa::AdvisoryField<A>{50,A::printing},
         pa::AdvisoryField<std::uint16_t>{50,0},{}},{1,1,0}};
    auto empty=known;empty.observation.activity.reset();empty.observation.progress_permille.reset();
    empty.revisions={};empty.observation.evaluated_at=151;
    {
        PrinterReceiptPresentation p(cfg,token);
        check(p.project(known,60).progress_permille.value==0,"current zero");
        auto stale=p.project(empty,151);
        check(stale.state==D::stale&&stale.activity.age_us==101&&stale.progress_permille.age_us==101&&
              !stale.activity.value&&!stale.progress_permille.value,"metadata-only expiry");
        auto fresh=known;fresh.observation.evaluated_at=152;
        fresh.observation.activity->observed_at=152;fresh.observation.progress_permille->observed_at=152;
        fresh.revisions={2,2,0};
        check(p.project(fresh,152).progress_permille.state==D::current,"fresh revision after expiry");
        check(p.project({},153).state==D::unavailable&&p.project(fresh,154).state==D::unavailable,"retired never reused");
    }
    {
        PrinterReceiptPresentation p(cfg,token);
        check(p.project(empty,151).progress_permille.state==D::unavailable,"unobserved is not stale");
    }
    {
        PrinterReceiptPresentation p(cfg,token);
        (void)p.project(known,60);auto early=empty;early.observation.evaluated_at=61;
        check(p.project(early,61).state==D::invalid,"premature disappearance");
    }
    {
        PrinterReceiptPresentation p(cfg,token);
        auto foreign=known;foreign.observation.identity->source.model=2;
        check(p.project(foreign,60).state==D::invalid,"foreign identity");
    }
    {
        auto wrong=token;wrong.lane=TransportLane::http;PrinterReceiptPresentation p(cfg,wrong);
        check(p.project(known,60).state==D::invalid,"wrong lane");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto out=known;out.observation.progress_permille->value=1001;
        check(p.project(out,60).state==D::invalid,"range");
    }
    {
        PrinterReceiptPresentation p(cfg,token);(void)p.project(known,60);
        auto changed=known;changed.observation.evaluated_at=61;changed.observation.progress_permille->observed_at=61;
        check(p.project(changed,61).state==D::invalid,"same revision cannot refresh receipt");
    }
    {
        PrinterReceiptPresentation p(cfg,token);(void)p.project(known,60);
        check(p.project(known,59).state==D::invalid,"backward clock");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto unknown=known;unknown.observation.progress_permille->value.reset();
        check(p.project(unknown,60).progress_permille.state==D::unknown,"explicit unknown");
    }
}
}
