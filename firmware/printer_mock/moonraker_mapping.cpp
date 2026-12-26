#include "moonraker_mapping.hpp"
#include <cmath>
#include <limits>
namespace thm::printer_mock {
namespace {
std::optional<Job> job(std::string_view s) noexcept {
    if(s=="standby")return Job::idle;
    if(s=="printing")return Job::printing;
    if(s=="paused")return Job::paused;
    if(s=="complete")return Job::complete;
    if(s=="error")return Job::fault;
    if(s=="cancelled")return Job::cancelled;
    return {};
}
std::optional<std::int32_t> temperature(double c) noexcept {
    if(!std::isfinite(c))return {};
    double const rounded=std::round(c*1000.0);
    if(!std::isfinite(rounded)||rounded<static_cast<double>(std::numeric_limits<std::int32_t>::min())||
       rounded>static_cast<double>(std::numeric_limits<std::int32_t>::max()))return {};
    return static_cast<std::int32_t>(rounded);
}
template<class To,class From,class Convert>
void map_sample(Sample<To>& out,Sample<From> const& in,Convert convert) noexcept {
    // The caller supplies a freshly value-initialized result slot.
    out.sequence=in.sequence;
    out.observed_at=in.observed_at;
    out.kind=InputKind::invalid;
    if(in.kind==InputKind::null_value&&!in.value)out.kind=InputKind::null_value;
    if(in.kind==InputKind::value&&in.value){
        out.value=convert(*in.value);
        if(out.value)out.kind=InputKind::value;
    }
}
}
Patch map_moonraker(MoonrakerPatch const& in,std::uint64_t selected_sensor) noexcept {
    Patch out{};
    if(in.print_stats_state)map_sample(out.job.emplace(),*in.print_stats_state,job);
    if(selected_sensor&&in.temperature_sensor==selected_sensor&&in.temperature_celsius)
        map_sample(out.chamber_millicelsius.emplace(),*in.temperature_celsius,temperature);
    return out;
}
}
