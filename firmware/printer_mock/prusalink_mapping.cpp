#include "prusalink_mapping.hpp"

namespace thm::printer_mock {
namespace {
std::optional<Job> map_state(std::string_view s) noexcept {
    if(s=="PRINTING")return Job::printing;
    if(s=="PAUSED")return Job::paused;
    if(s=="FINISHED")return Job::complete;
    if(s=="STOPPED")return Job::stopped;
    if(s=="ERROR")return Job::fault;
    return {};
}
}
PrusaObservation map_prusalink(PrusaJobResponse const& in) noexcept {
    if(in.status!=200&&in.status!=204)return {PrusaResult::unavailable,{},{}};
    if(!in.sequence)return {PrusaResult::malformed,{},{}};
    if(in.status==204){
        if(in.body_present||in.job)return {PrusaResult::malformed,{},{}};
        // HTTP no content is an explicit absence observation, not idle/off.
        return {PrusaResult::no_current_job,{},
            {Sample<Job>{in.sequence,in.observed_at,InputKind::null_value,{}},{}}};
    }
    if(!in.body_present||!in.job||!in.job->id)
        return {PrusaResult::malformed,{},{}};
    auto const& job=*in.job;
    if(job.state_kind!=InputKind::value||!job.state)
        return {PrusaResult::malformed,{},{}};
    auto const mapped=map_state(*job.state);
    if(!mapped)return {PrusaResult::malformed,{},{}};
    return {PrusaResult::job_observed,job.id,
        {Sample<Job>{in.sequence,in.observed_at,InputKind::value,mapped},{}}};
}
}
