#include "thm/protocol_messages.hpp"
namespace thm::candidate {
std::optional<ProtocolMessage> parse_mqtt_publish(SessionPayload const& p,std::string_view topic) noexcept {
    if(!protocol_detail::valid(p,TransportLane::mqtt)||p.size<5||p.bytes[0]!=0x30||topic.empty()||topic.size()>session_capacity)return {};
    for(unsigned char c:std::span(reinterpret_cast<unsigned char const*>(topic.data()),topic.size()))
        if(c<0x21||c>0x7e||c=='+'||c=='#')return {};
    std::size_t offset=2,remaining=p.bytes[1]&0x7fU;
    if(p.bytes[1]&0x80U){
        if(p.size<6||!p.bytes[2]||(p.bytes[2]&0x80U))return {};
        remaining+=static_cast<std::size_t>(p.bytes[2])*128U;++offset;
    }
    if(remaining!=p.size-offset||remaining<3)return {};
    auto const count=static_cast<std::size_t>(p.bytes[offset])*256U+p.bytes[offset+1];
    offset+=2;
    if(count!=topic.size()||count>=p.size-offset)return {};
    for(std::size_t i=0;i<count;++i)if(p.bytes[offset+i]!=static_cast<std::uint8_t>(topic[i]))return {};
    return protocol_detail::copy(p,offset+count);
}
std::optional<ProtocolMessage> MqttMessageReader::read(SessionToken t,std::string_view topic,std::optional<NetworkTick> now) const noexcept {
    auto p=session_.read(t,now);return p?parse_mqtt_publish(*p,topic):std::nullopt;
}
}
