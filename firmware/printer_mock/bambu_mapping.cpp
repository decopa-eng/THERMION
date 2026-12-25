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
}
bool BambuObserver::begin(Context const& c,std::uint64_t now) noexcept {
    if(!observer_.begin(c,now)){
        if(!observer_.observe(now).session)retire();
        return false;
    }
    context_=c;ordinal_=0;return true;
}
void BambuObserver::retire() noexcept {
    observer_.retire();context_.reset();ordinal_=0;
}
BambuResult BambuObserver::apply(BambuReport const& r,std::uint64_t now) noexcept {
    if(!observer_.observe(now).session){retire();return BambuResult::ignored;}
    if(!context_||r.session!=context_->session)return BambuResult::ignored;
    auto const& cap=context_->supported;
    bool const full=r.kind==ReportKind::full;
    if((!full&&r.kind!=ReportKind::delta)||r.continuity!=Evidence::verified||
       ordinal_==std::numeric_limits<std::uint64_t>::max()||r.ordinal!=ordinal_+1||
       (!ordinal_&&!full)||
       (full&&((cap.job&&!r.legacy_job)||(cap.chamber_temperature&&!r.chamber_millicelsius)))||
       (r.legacy_job&&r.legacy_job->sequence!=r.ordinal)||
       (r.chamber_millicelsius&&r.chamber_millicelsius->sequence!=r.ordinal)){
        retire();return BambuResult::retired;
    }
    Patch p{};
    if(r.legacy_job)p.job=convert(*r.legacy_job);
    p.chamber_millicelsius=r.chamber_millicelsius;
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
