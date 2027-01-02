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
    // Four complete-report dialects share a single receipt and revision.
    {
        PrinterReceiptPresentation p(cfg,token);auto mixed=known;mixed.revisions.progress=2;
        check(p.project(mixed,60).state==D::invalid,"cross-report revision");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto mixed=known;mixed.observation.progress_permille->observed_at=49;
        check(p.project(mixed,60).state==D::invalid,"cross-report receipt tick");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto mixed=known;mixed.observation.activity.reset();mixed.revisions.activity=0;
        check(p.project(mixed,60).state==D::invalid,"one-sided report");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto inactive=known;inactive.observation.activity->value=A::idle;
        check(p.project(inactive,60).state==D::invalid,"idle cannot publish progress");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto uncertain=known;uncertain.observation.activity->value.reset();
        check(p.project(uncertain,60).state==D::invalid,"unknown activity cannot publish progress");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto expired=known;expired.observation.activity->value=A::fault;
        check(p.project(expired,151).state==D::invalid,"expired contradiction still invalid");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto first=known;first.observation.evaluated_at=60;
        (void)p.project(first,60);
        check(p.project(known,61).state==D::invalid,"backward evaluation at forward clock");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto inactive=known;inactive.observation.activity->value=A::idle;
        inactive.observation.progress_permille->value.reset();const auto v=p.project(inactive,60);
        check(v.activity.value==A::idle&&v.progress_permille.state==D::unknown&&!v.progress_permille.value,"idle with unknown progress");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto uncertain=known;uncertain.observation.activity->value.reset();
        uncertain.observation.progress_permille->value.reset();const auto v=p.project(uncertain,60);
        check(v.activity.state==D::unknown&&v.progress_permille.state==D::unknown&&!v.progress_permille.value,"explicit paired unknowns");
    }
    {
        PrinterReceiptPresentation p(cfg,token);auto chamber=known;chamber.observation.chamber_milli_c=pa::AdvisoryField<std::int32_t>{50,0};chamber.revisions.chamber=1;
        check(p.project(chamber,60).state==D::invalid,"unsupported chamber cannot be observed zero");
    }
}
}
