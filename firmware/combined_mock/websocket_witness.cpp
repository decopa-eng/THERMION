#include "thm/mock_websocket.hpp"
#include <array>
#include <cstdint>
// Synthetic decoded frame witness; no RFC wire, socket or TLS provider.
namespace {
#if THM_WEB_RETAIN == 9
volatile std::uint32_t websocket_sink{};
#endif
}
void combined_websocket_witness(){
#if THM_WEB_RETAIN == 9
    using namespace thm;
    constexpr std::uint64_t link=1;
    constexpr WsSessionId sid{link,1};
    constexpr std::array<std::uint8_t,2> bytes{1,2};
    MockWebSocket owner({100,50,2,4,7});
    std::uint32_t sum=static_cast<std::uint32_t>(owner.begin(link,0));
    sum+=static_cast<std::uint32_t>(owner.step(sid,WsStep::connected,0,link,0));
    sum+=static_cast<std::uint32_t>(owner.step(sid,WsStep::peer_verified,7,link,0));
    sum+=static_cast<std::uint32_t>(owner.step(sid,WsStep::ready,0,link,0));
    sum+=static_cast<std::uint32_t>(owner.frame(sid,1,WsKind::binary,false,bytes,link,0));
    sum+=static_cast<std::uint32_t>(owner.frame(sid,2,WsKind::continuation,true,bytes,link,0));
    auto const message=owner.take(sid,link,0);
    if(message)sum+=message->bytes[0];
    sum+=static_cast<std::uint32_t>(owner.observe(link,0).phase);
    owner.cancel();
    sum+=static_cast<std::uint32_t>(owner.cleanup_complete(sid,link,0));
    websocket_sink=sum;
#endif
}
