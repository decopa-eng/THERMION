#include "bambu_mapping.hpp"
#include <limits>

namespace thm::printer_mock {
namespace {
std::optional<Job> map_job(std::string_view s) noexcept {
    if(s=="RUNNING")return Job::printing;
    if(s=="PAUSE")return Job::paused;
    if(s=="FINISH")return Job::complete;
    if(s=="FAILED")return Job::fault;
    // Transitional, ambiguous and undocumented states are not idle/off.
    return {};
}
Sample<Job> convert(Sample<std::string_view> const& s) noexcept {
    Sample<Job> out{s.sequence,s.observed_at,InputKind::invalid,{}};
    if(s.kind==InputKind::null_value&&!s.value)out.kind=InputKind::null_value;
    if(s.kind==InputKind::value&&s.value){
        out.value=map_job(*s.value);
        if(out.value)out.kind=InputKind::value;
    }
    return out;
}
Sample<std::int32_t> normalize(Sample<std::int32_t> const& s) noexcept {
    if((s.kind==InputKind::value&&s.value)||
       (s.kind==InputKind::null_value&&!s.value))return s;
    return {s.sequence,s.observed_at,InputKind::invalid,{}};
}
Sample<std::int32_t> unpack(Sample<std::uint32_t> const& s,PackedUnits units) noexcept {
    Sample<std::int32_t> out{s.sequence,s.observed_at,InputKind::invalid,{}};
    if(units!=PackedUnits::whole_celsius)return out;
    if(s.kind==InputKind::null_value&&!s.value)out.kind=InputKind::null_value;
    if(s.kind==InputKind::value&&s.value){
        // The maximum uint16 value times 1000 fits signed int32.
        out.kind=InputKind::value;
        out.value=static_cast<std::int32_t>(*s.value&0xffffU)*1000;
    }
    return out;
}
}
bool BambuObserver::begin(Context const& c,std::uint64_t now,PackedUnits units) noexcept {
    if(units!=PackedUnits::unknown&&units!=PackedUnits::whole_celsius)return false;
    if(!observer_.begin(c,now)){
        if(!observer_.observe(now).session)retire();
        return false;
    }
    context_=c;ordinal_=0;units_=units;return true;
}
void BambuObserver::retire() noexcept {
    observer_.retire();context_.reset();ordinal_=0;units_=PackedUnits::unknown;
}
BambuResult BambuObserver::apply(BambuReport const& r,std::uint64_t now) noexcept {
    // Unrelated-session input cannot advance or regress the current clock.
    if(!context_||r.session!=context_->session)return BambuResult::ignored;
    // Both contexts are installed/retired together. An empty patch checks
    // the same session and monotonic clock without projecting field views.
    Patch p{};
    auto const preflight=observer_.apply(r.session,p,now);
    if(preflight.job!=FieldResult::omitted||preflight.chamber_temperature!=FieldResult::omitted){
        retire();return BambuResult::retired;
    }
    auto const& cap=context_->supported;
    bool const full=r.kind==ReportKind::full;
    if((!full&&r.kind!=ReportKind::delta)||r.continuity!=Evidence::verified||
       ordinal_==std::numeric_limits<std::uint64_t>::max()||r.ordinal!=ordinal_+1||
       (!ordinal_&&!full)||
       (full&&((cap.job&&!r.legacy_job)||(cap.chamber_temperature&&!r.chamber_millicelsius&&!r.packed_chamber)))||
       (r.legacy_job&&r.legacy_job->sequence!=r.ordinal)||
       (r.chamber_millicelsius&&r.chamber_millicelsius->sequence!=r.ordinal)||
       (r.packed_chamber&&r.packed_chamber->sequence!=r.ordinal)||
       (cap.chamber_temperature&&r.chamber_millicelsius&&r.packed_chamber&&
        r.chamber_millicelsius->observed_at!=r.packed_chamber->observed_at)){
        retire();return BambuResult::retired;
    }
    if(r.legacy_job)p.job=convert(*r.legacy_job);
    if(r.chamber_millicelsius)p.chamber_millicelsius=normalize(*r.chamber_millicelsius);
    if(r.packed_chamber){
        auto const decoded=unpack(*r.packed_chamber,units_);
        if(!p.chamber_millicelsius)p.chamber_millicelsius=decoded;
        else if(p.chamber_millicelsius->kind!=decoded.kind||
                p.chamber_millicelsius->value!=decoded.value)
            p.chamber_millicelsius=Sample<std::int32_t>{
                decoded.sequence,decoded.observed_at,InputKind::invalid,{}};
    }
    auto const result=observer_.apply(r.session,p,now);
    // A rejected present supported field makes the baseline ambiguous.
    if((cap.job&&p.job&&result.job==FieldResult::ignored)||
       (cap.chamber_temperature&&p.chamber_millicelsius&&result.chamber_temperature==FieldResult::ignored)){
        retire();return BambuResult::retired;
    }
    ordinal_=r.ordinal;return BambuResult::observed;
}
View BambuObserver::observe(std::uint64_t now) noexcept {
    auto v=observer_.observe(now);
    if(!v.session){retire();return {};}
    return v;
}
}
