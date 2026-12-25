#include "thm/mock_mqtt.hpp"
#include <array>
#include <cstdint>
// Synthetic link-only retention witness, not real MQTT or peer trust.
namespace {
#if THM_WEB_RETAIN >= 8
volatile std::uint32_t mqtt_sink{};
#endif
}
void combined_mqtt_witness(){
#if THM_WEB_RETAIN >= 8
    using namespace thm;
    constexpr std::uint64_t link=1;
    constexpr MqttSessionId sid{link,1};
    constexpr MqttMessageId mid{sid,1};
    constexpr std::array<std::uint8_t,2> bytes{1,2};
    MockMqtt owner({100,2,4,7});
    std::uint32_t sum=static_cast<std::uint32_t>(owner.begin(link,0));
    sum+=static_cast<std::uint32_t>(owner.step(sid,MqttStep::connected,0,link,0));
    sum+=static_cast<std::uint32_t>(owner.step(sid,MqttStep::peer_verified,7,link,0));
    sum+=static_cast<std::uint32_t>(owner.step(sid,MqttStep::ready,0,link,0));
    sum+=static_cast<std::uint32_t>(owner.enqueue(sid,bytes,link,0));
    auto const out=owner.dispatch(sid,link,0);
    if(out)sum+=out->bytes[0];
    sum+=static_cast<std::uint32_t>(owner.acknowledge(mid,link,0));
    auto const delivered=owner.take_delivery(sid,link,0);
    sum+=delivered?1U:0U;
    sum+=static_cast<std::uint32_t>(owner.inbound_begin(mid,bytes.size(),link,0));
    sum+=static_cast<std::uint32_t>(owner.inbound_append(mid,0,bytes,link,0));
    sum+=static_cast<std::uint32_t>(owner.inbound_complete(mid,link,0));
    auto const in=owner.take_inbound(sid,link,0);
    if(in)sum+=in->bytes[0];
    sum+=static_cast<std::uint32_t>(owner.observe(link,0).phase);
    owner.cancel();
    sum+=static_cast<std::uint32_t>(owner.cleanup_complete(sid,link,0));
    mqtt_sink=sum;
#endif
}
