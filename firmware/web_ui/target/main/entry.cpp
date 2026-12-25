#include "web_asset.hpp"
#include "web_lifecycle.hpp"
#include <cstdint>
namespace {
volatile std::uint32_t fixture_sink{};
}
extern "C" void app_main(){
    // Retention witness only. Never run or flash this link experiment.
#if THM_WEB_RETAIN == 2
    using namespace thm;
    constexpr auto admission=WebAdmission::admitted;
    auto const plan=plan_web_preview({admission,WebMethod::get,WebRoute::preview,true,"gzip"});
    WebTransferObservation const observation{{1,1},0,admission};
    WebPreviewLifecycle lifecycle(plan,WebHeaderCommit::confirmed,observation,{100,10});
    auto const offered=lifecycle.offer(observation,512);
    bool const written=lifecycle.acknowledge(observation,offered.offer.ticket,offered.offer.bytes.size());
    bool const active=lifecycle.poll(observation);
    lifecycle.cancel(observation.scope);
    fixture_sink=static_cast<std::uint32_t>(lifecycle.acknowledged())+
        static_cast<std::uint32_t>(lifecycle.end())+static_cast<std::uint32_t>(written)+
        static_cast<std::uint32_t>(active);
#elif THM_WEB_RETAIN == 1
    auto const response=thm::select_web_asset(true,"gzip");
    auto const chunk=thm::web_asset_chunk(response,0,512);
    fixture_sink=chunk.empty()?0U:static_cast<std::uint32_t>(chunk.front())+
        static_cast<std::uint32_t>(response.body.size());
#else
    fixture_sink=0U;
#endif
}
