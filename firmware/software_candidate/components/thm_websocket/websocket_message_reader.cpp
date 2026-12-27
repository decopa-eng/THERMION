#include "thm/protocol_messages.hpp"
namespace thm::candidate {
namespace {
// Strict Unicode scalar decoding: reject overlong sequences, surrogates,
// out-of-range code points, lone continuations and incomplete sequences.
constexpr bool utf8(std::span<std::uint8_t const> s) noexcept {
    std::size_t i{};
    while(i<s.size()){
        auto c=s[i++];if(c<0x80)continue;
        unsigned n{};std::uint32_t v{},minimum{};
        if(c>=0xc2&&c<=0xdf){n=1;v=c&0x1fU;minimum=0x80;}
        else if(c>=0xe0&&c<=0xef){n=2;v=c&0x0fU;minimum=0x800;}
        else if(c>=0xf0&&c<=0xf4){n=3;v=c&0x07U;minimum=0x10000;}
        else return false;
        if(n>s.size()-i)return false;
        while(n--){auto b=s[i++];if((b&0xc0U)!=0x80U)return false;v=(v<<6U)|(b&0x3fU);}
        if(v<minimum||v>0x10ffff||(v>=0xd800&&v<=0xdfff))return false;
    }
    return true;
}
}
std::optional<ProtocolMessage> parse_websocket_text(SessionPayload const& p) noexcept {
    if(!protocol_detail::valid(p,TransportLane::websocket)||p.size<3||p.bytes[0]!=0x81||(p.bytes[1]&0x80U))return {};
    std::size_t offset=2,length=p.bytes[1];
    if(length==127)return {};
    if(length==126){
        if(p.size<4)return {};
        length=static_cast<std::size_t>(p.bytes[2])*256U+p.bytes[3];offset=4;
        if(length<126)return {};
    }
    if(!length||length!=p.size-offset||!utf8(std::span(p.bytes).subspan(offset,length)))return {};
    return protocol_detail::copy(p,offset);
}
std::optional<ProtocolMessage> WebSocketMessageReader::read(SessionToken t,std::optional<NetworkTick> now) const noexcept {
    auto p=session_.read(t,now);return p?parse_websocket_text(*p):std::nullopt;
}
}
