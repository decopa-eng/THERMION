#pragma once
#include "printer_advisory_presentation.hpp"

namespace thm::qualification {
// Passive, provider-neutral presentation for an explicitly bound fixture
// session. Never selects a provider, reads a transport, grants trust, or
// caches a value. Receipt metadata alone distinguishes expired from absent
// after the owner has correctly removed stale fields from its live view.
class PrinterReceiptPresentation final {
    using D=AdvisoryDisplayState;
    struct Receipt {std::uint64_t revision{};NetworkTick observed{};};
    pa::AdvisoryConfig const profile_;
    SessionToken const session_;
    Receipt activity_{},progress_{};
    std::optional<NetworkTick> last_{};
    bool retired_{};
    template<class T> [[nodiscard]] AdvisoryDisplayField<T> field(pa::AdvisoryPatch<T> const& value,
        std::uint64_t revision,NetworkTick evaluated,NetworkTick now,Receipt& receipt) noexcept {
        auto view=present_advisory_field(value,revision,evaluated,now,profile_.maximum_age);
        if(view.state==D::invalid)return view;
        if(value){
            if(revision<receipt.revision||(receipt.revision&&value->observed_at<receipt.observed)||
               (revision==receipt.revision&&value->observed_at!=receipt.observed))return {D::invalid,{},{}};
            receipt={revision,value->observed_at};
        }else if(receipt.revision){
            if(receipt.observed>now||now-receipt.observed<=profile_.maximum_age)return {D::invalid,{},{}};
            view={D::stale,{},now-receipt.observed};
        }
        return view;
    }
    [[nodiscard]] SyntheticPrinterPresentation retire(D state) noexcept {
        retired_=true;activity_={};progress_={};SyntheticPrinterPresentation r{};r.state=state;return r;
    }
public:
    PrinterReceiptPresentation(pa::AdvisoryConfig cfg,SessionToken token) noexcept:profile_(cfg),session_(token){}
    PrinterReceiptPresentation(PrinterReceiptPresentation const&)=delete;
    PrinterReceiptPresentation& operator=(PrinterReceiptPresentation const&)=delete;
    [[nodiscard]] SyntheticPrinterPresentation project(NativeAdvisory const& sample,
        std::optional<NetworkTick> now) noexcept {
        if(retired_)return {};
        using P=pa::PrinterProvider;
        const auto p=profile_.source.provider;
        if((p!=P::bambu&&p!=P::klipper&&p!=P::prusa&&p!=P::snapmaker)||
           !profile_.source.model||!profile_.source.firmware||!profile_.maximum_age||
           !profile_.activity_supported||!profile_.progress_supported||profile_.chamber_supported||
           session_.lane!=(p==P::bambu?TransportLane::mqtt:TransportLane::http)||
           !session_.network.link||!session_.network.address||!session_.session||!session_.operation)
            return retire(D::invalid);
        if(!now)return retire(D::unavailable);
        if(last_&&*now<*last_)return retire(D::invalid);
        last_=now;
        auto const& o=sample.observation;
        if(!sample.network&&!sample.lane&&!o.identity&&!o.evaluated_at&&!o.activity&&!o.progress_permille&&
           !o.chamber_milli_c&&!sample.revisions.activity&&!sample.revisions.progress&&!sample.revisions.chamber)
            return retire(D::unavailable);
        if(sample.network!=session_.network||sample.lane!=session_.lane||
           o.identity!=pa::PrinterSession{profile_.source,session_.network.link,session_.session}||
           !o.evaluated_at||*o.evaluated_at>*now||o.chamber_milli_c||sample.revisions.chamber||
           (o.activity&&o.activity->value&&!valid_display_activity(*o.activity->value))||
           (o.progress_permille&&o.progress_permille->value&&*o.progress_permille->value>1000))
            return retire(D::invalid);
        auto activity=field(o.activity,sample.revisions.activity,*o.evaluated_at,*now,activity_);
        auto progress=field(o.progress_permille,sample.revisions.progress,*o.evaluated_at,*now,progress_);
        if(activity.state==D::invalid||progress.state==D::invalid)return retire(D::invalid);
        // An old evaluation cannot hold a current value even if a contradictory
        // producer returned an apparently fresh field; do not retain identity.
        if(*now-*o.evaluated_at>profile_.maximum_age)return retire(D::stale);
        const bool stale=activity.state==D::stale||progress.state==D::stale;
        return {stale?D::stale:D::current,profile_.source,activity,progress,D::unsupported};
    }
};
}
