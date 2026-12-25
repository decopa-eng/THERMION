#include "thm/mock_wifi_supervision.hpp"
#include <cstdint>
// Link-only synthetic witness. Not a radio, socket or product provider.
namespace {
#if THM_WEB_RETAIN >= 6
volatile std::uint32_t wifi_sink{};
#endif
}
void combined_wifi_witness(){
#if THM_WEB_RETAIN >= 6
    using namespace thm;
    MockWifiSupervision owner({10,2,3,3},5);
    constexpr WifiIpv4Tuple tuple{1,0,0};
    auto const started=owner.start(0);
    auto const association=owner.post({1,1,LinkEventKind::associated});
    auto const ip=owner.post({1,2,LinkEventKind::ip_ready},tuple);
    (void)owner.service(0);
    auto const view=owner.service(0,WifiHealthEvidence{1,0,0,tuple,WifiHealthVerdict::no_contradiction});
    owner.notify_loss();
    auto const cleaned=owner.cleanup_complete(1,true,1);
    owner.stop();
    wifi_sink=static_cast<std::uint32_t>(started)+static_cast<std::uint32_t>(association)+
        static_cast<std::uint32_t>(ip)+static_cast<std::uint32_t>(cleaned)+
        (view&&view->link_token?1U:0U);
#endif
}
