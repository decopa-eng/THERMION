#include "unverified_http_reply.hpp"
#include <string_view>
namespace thm::qualification {
using candidate::ApiOperation;
std::optional<UnverifiedHttpReply> decode_unverified_http_reply(
    std::span<std::uint8_t const> bytes,ApiOperation expected,bool eof) noexcept {
    constexpr std::string_view header="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: ";
    if(!eof||bytes.size()>192)return {};
    const bool status=expected==ApiOperation::status;
    if(!status&&expected!=ApiOperation::stop)return {};
    const std::string_view suffix=status?"28\r\n\r\n":"2\r\n\r\n";
    const std::size_t body_size=status?28U:2U;
    if(bytes.size()!=header.size()+suffix.size()+body_size)return {};
    std::size_t i{};
    for(char c:header)if(bytes[i++]!=static_cast<std::uint8_t>(c))return {};
    for(char c:suffix)if(bytes[i++]!=static_cast<std::uint8_t>(c))return {};
    if(bytes[i++]!=2||bytes[i++]!=(status?1:2))return {};
    UnverifiedHttpReply out{};
    if(!status){out.claim=ClaimedReply::mock_stop;return out;}
    out.claim=ClaimedReply::status;
    out.intent=bytes[i++];out.flags=bytes[i++];
    auto u64=[&](){std::uint64_t v{};for(unsigned j=0;j<8;++j)v=(v<<8)|bytes[i++];return v;};
    out.generation=u64();out.captured_at=u64();out.expiry=u64();
    if(out.intent>4||out.flags>7||!out.generation)return {};
    const bool ready=(out.flags&1U)!=0,terminal=(out.flags&2U)!=0,expires=(out.flags&4U)!=0;
    if(out.intent==0){
        if(expires||out.expiry||(ready&&terminal))return {};
    }else if(!ready||terminal||!expires||out.expiry<=out.captured_at)return {};
    return out;
}
}
