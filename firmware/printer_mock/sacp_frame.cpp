#include "sacp_frame.hpp"

namespace thm::printer_mock {
namespace {
constexpr std::uint16_t le16(std::span<std::uint8_t const> b) noexcept {
    return static_cast<std::uint16_t>(std::uint32_t{b[0]}+256U*std::uint32_t{b[1]});
}
// CRC-8 polynomial division, x^8+x^2+x+1, initial remainder zero.
std::uint8_t header_crc(std::span<std::uint8_t const> b) noexcept {
    unsigned remainder=0;
    for(auto byte:b){
        remainder^=byte;
        for(unsigned bit=0;bit<8;++bit){
            remainder*=2U;
            if(remainder>=256U)remainder^=0x107U;
        }
    }
    return static_cast<std::uint8_t>(remainder);
}
// Big-endian pairs, unpaired final byte in LOW position (SACP variant).
// The bounded body cannot overflow uint32 even with all words 0xffff.
std::uint16_t body_checksum(std::span<std::uint8_t const> body) noexcept {
    std::uint32_t sum=0;
    for(std::size_t i=0;i+1<body.size();i+=2)
        sum+=256U*std::uint32_t{body[i]}+body[i+1];
    if(body.size()%2U)sum+=body.back();
    // End-around carry, including the all-ones representation of zero.
    sum=(sum&0xffffU)+(sum>>16U);
    sum=(sum&0xffffU)+(sum>>16U);
    return static_cast<std::uint16_t>(0xffffU-sum);
}
SacpFrame fail(SacpFrameStatus s) noexcept {return {s,{}};}
}
SacpFrame inspect_sacp(std::span<std::uint8_t const> raw) noexcept {
    if(raw.size()<7)return fail(SacpFrameStatus::truncated);
    if(raw[0]!=0xaa||raw[1]!=0x55)return fail(SacpFrameStatus::wrong_marker);
    if(header_crc(raw.first(6))!=raw[6])return fail(SacpFrameStatus::header_crc);
    std::size_t const length=le16(raw.subspan(2,2));
    if(length<8||length>sacp_length_cap)return fail(SacpFrameStatus::length_outside_policy);
    if(raw[4]!=1)return fail(SacpFrameStatus::unsupported_version);
    if(raw[5]>2)return fail(SacpFrameStatus::unsupported_peer);
    if(raw.size()!=length+7U)return fail(SacpFrameStatus::size_mismatch);
    if(body_checksum(raw.subspan(7,length-2))!=le16(raw.last(2)))
        return fail(SacpFrameStatus::checksum);
    if(raw[7]>2)return fail(SacpFrameStatus::unsupported_peer);
    if(raw[8]>1)return fail(SacpFrameStatus::unsupported_attribute);
    return {SacpFrameStatus::decoded,SacpHeader{raw[5],raw[7],
        static_cast<SacpAttribute>(raw[8]),le16(raw.subspan(9,2)),raw[11],raw[12],length-8}};
}
}
