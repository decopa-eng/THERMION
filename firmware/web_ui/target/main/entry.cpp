#include "web_asset.hpp"
#include <cstdint>
namespace {
volatile std::uint32_t fixture_sink{};
}
extern "C" void app_main(){
    // Retention witness only. Never run or flash this link experiment.
#if THM_WEB_RETAIN
    auto const response=thm::select_web_asset(true,"gzip");
    auto const chunk=thm::web_asset_chunk(response,0,512);
    fixture_sink=chunk.empty()?0U:static_cast<std::uint32_t>(chunk.front())+
        static_cast<std::uint32_t>(response.body.size());
#else
    fixture_sink=0U;
#endif
}
