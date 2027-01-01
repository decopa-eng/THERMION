#pragma once
#include "thm/native_advisory_contract.hpp"

namespace thm::qualification {
namespace pa=thm::offline;
using candidate::NativeAdvisory;
using candidate::NetworkIdentity;
using candidate::NetworkTick;
using candidate::SessionToken;
using candidate::TransportLane;
// A pure, explicitly synthetic read-only Moonraker presentation. This does
// not select a provider, run a transport, hold authority or accept input.
// The selected application has no admitted provider and cannot use this
// fixture result as physical status or an operational control input.
enum class AdvisoryDisplayState : std::uint8_t { unavailable, invalid, current, stale, unknown, unsupported };
template<class T> struct AdvisoryDisplayField {
    AdvisoryDisplayState state{AdvisoryDisplayState::unavailable};
    std::optional<T> value{};
    std::optional<NetworkTick> age_us{};
};
struct SyntheticPrinterPresentation {
    AdvisoryDisplayState state{AdvisoryDisplayState::unavailable};
    std::optional<pa::PrinterSource> fixture_identity{};
    AdvisoryDisplayField<pa::PrinterActivity> activity{};
    AdvisoryDisplayField<std::uint16_t> progress_permille{};
    AdvisoryDisplayState chamber{AdvisoryDisplayState::unsupported};
};
template<class T> [[nodiscard]] constexpr AdvisoryDisplayField<T> present_advisory_field(
    pa::AdvisoryPatch<T> const& field,std::uint64_t revision,NetworkTick evaluated,
    NetworkTick now,NetworkTick limit) noexcept {
    using D=AdvisoryDisplayState;
    if(!field)return {revision?D::invalid:D::unavailable,{},{}};
    if(!revision||field->observed_at>evaluated||evaluated>now)return {D::invalid,{},{}};
    const auto age=now-field->observed_at;
    if(age>limit)return {D::stale,{},age};
    if(!field->value)return {D::unknown,{},age};
    return {D::current,field->value,age};
}
[[nodiscard]] constexpr bool valid_display_activity(pa::PrinterActivity a) noexcept {
    switch(a){
    case pa::PrinterActivity::idle:case pa::PrinterActivity::printing:
    case pa::PrinterActivity::paused:case pa::PrinterActivity::fault:return true;
    default:return false;
    }
}
[[nodiscard]] constexpr SyntheticPrinterPresentation synthetic_moonraker_presentation(
    NativeAdvisory const& sample,pa::AdvisoryConfig const& cfg,SessionToken expected,
    std::optional<NetworkTick> now) noexcept {
    using D=AdvisoryDisplayState;
    const auto invalid=[]() constexpr {
        SyntheticPrinterPresentation r{};r.state=D::invalid;return r;
    };
    // Explicit fixture selection: do not infer a printer model or capability
    // from a payload, and do not admit chamber readings or other providers.
    if(cfg.source.provider!=pa::PrinterProvider::klipper||!cfg.source.model||
       !cfg.source.firmware||!cfg.activity_supported||!cfg.progress_supported||
       cfg.chamber_supported||!cfg.maximum_age||expected.lane!=TransportLane::http||
       !expected.network.link||!expected.network.address||!expected.session||!expected.operation)
        return invalid();
    const auto& o=sample.observation;
    if(!sample.network&&!sample.lane&&!o.identity&&!o.evaluated_at&&
       !o.activity&&!o.progress_permille&&!o.chamber_milli_c&&
       !sample.revisions.activity&&!sample.revisions.progress&&!sample.revisions.chamber)return {};
    if(!sample.network||*sample.network!=expected.network||!sample.lane||
       *sample.lane!=expected.lane||!o.identity||
       *o.identity!=pa::PrinterSession{cfg.source,expected.network.link,expected.session}||
       !o.evaluated_at||o.chamber_milli_c||sample.revisions.chamber)
        return invalid();
    if(!now)return {};
    if(*o.evaluated_at>*now)return invalid();
    // Validate the field/revision relation and value domains even for
    // an expired snapshot; contradictory data is invalid, not just old.
    const auto activity=present_advisory_field(o.activity,sample.revisions.activity,*o.evaluated_at,*now,cfg.maximum_age);
    const auto progress=present_advisory_field(o.progress_permille,sample.revisions.progress,*o.evaluated_at,*now,cfg.maximum_age);
    if(activity.state==D::invalid||progress.state==D::invalid||
       (o.activity&&o.activity->value&&!valid_display_activity(*o.activity->value))||
       (o.progress_permille&&o.progress_permille->value&&*o.progress_permille->value>1000))
        return invalid();
    if(*now-*o.evaluated_at>cfg.maximum_age){
        SyntheticPrinterPresentation r{};r.state=D::stale;return r;
    }
    return {D::current,cfg.source,activity,progress,D::unsupported};
}
}
