#include "sacp_frame.hpp"
#include <array>
#include <cstdio>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr auto decoded=SacpFrameStatus::decoded;
// Fixed independently calculated synthetic vectors, no device captures.
constexpr std::array<std::uint8_t,15> empty{0xaa,0x55,0x08,0x00,0x01,0x00,0x78,0x01,0x01,0x34,0x12,0xfe,0xfd,0xee,0xcb};
constexpr std::array<std::uint8_t,16> odd{0xaa,0x55,0x09,0x00,0x01,0x00,0x6e,0x01,0x01,0x34,0x12,0xfe,0xfd,0x42,0xac,0xcb};
constexpr std::array<std::uint8_t,17> even{0xaa,0x55,0x0a,0x00,0x01,0x00,0x54,0x01,0x01,0x34,0x12,0xfe,0xfd,0x42,0x99,0x55,0x89};
constexpr std::array<std::uint8_t,18> carry{0xaa,0x55,0x0b,0x00,0x01,0x00,0x42,0x01,0x01,0x34,0x12,0xfe,0xfd,0xff,0xff,0xff,0xef,0xca};
// Independent test oracle: byte contribution weighted by position, then
// modulo 65535 with the one's-complement negative-zero exception.
void seal(std::span<std::uint8_t> bytes){
    unsigned c=0;
    for(auto b:bytes.first(6)){
        c^=b;
        for(int k=7;k>=0;--k){
            bool const top=(c&128U)!=0;
            c=((c<<1U)&255U)^(top?7U:0U);
        }
    }
    bytes[6]=static_cast<std::uint8_t>(c);
    std::uint64_t total=0;
    for(std::size_t n=7;n<bytes.size()-2;++n)
        total+=std::uint64_t{bytes[n]}*(((n-7)%2==0&&n+1<bytes.size()-2)?256U:1U);
    auto const folded=total==0?0U:1U+(total-1U)%65535U;
    auto const trailer=65535U-folded;
    bytes[bytes.size()-2]=static_cast<std::uint8_t>(trailer&255U);
    bytes.back()=static_cast<std::uint8_t>(trailer>>8U);
}
template<std::size_t N> void mutations(std::array<std::uint8_t,N> const& fixture){
    auto const result=inspect_sacp(fixture);
    check(result.status==decoded&&result.header&&result.header->payload_size==N-15,"fixed payload size");
    check(result.header&&result.header->sequence==0x1234&&result.header->receiver==0&&
          result.header->sender==1&&result.header->attribute==SacpAttribute::acknowledgement&&
          result.header->command_set==0xfe&&result.header->command_id==0xfd,"fixed header");
    auto sealed=fixture;seal(sealed);check(sealed==fixture,"oracle agrees with fixed vector");
    for(std::size_t n=0;n<N;++n){
        auto const r=inspect_sacp(std::span(fixture).first(n));
        check(r.status!=decoded&&!r.header,"every truncated prefix");
        for(unsigned bit=0;bit<8;++bit){
            auto changed=fixture;
            changed[n]^=static_cast<std::uint8_t>(1U<<bit);
            auto const bad=inspect_sacp(changed);
            check(bad.status!=decoded&&!bad.header,"single-bit corruption");
        }
    }
}
}
int main(){
    mutations(empty);mutations(odd);mutations(even);mutations(carry);
    auto p=odd;
    // Conventional network checksum puts the odd byte high; reject that variant.
    p[p.size()-2]=0xee;p.back()=0x89;
    check(inspect_sacp(p).status==SacpFrameStatus::checksum,"wrong odd-byte convention");
    std::array<std::uint8_t,32> combined{};
    for(std::size_t i=0;i<odd.size();++i){combined[i]=odd[i];combined[i+odd.size()]=odd[i];}
    check(inspect_sacp(combined).status==SacpFrameStatus::size_mismatch,"concatenation not one frame");
    for(unsigned raw=0;raw<256;++raw){
        p=odd;p[4]=static_cast<std::uint8_t>(raw);seal(p);
        check(inspect_sacp(p).status==(raw==1?decoded:SacpFrameStatus::unsupported_version),"version inventory");
        p=odd;p[5]=static_cast<std::uint8_t>(raw);seal(p);
        check(inspect_sacp(p).status==(raw<=2?decoded:SacpFrameStatus::unsupported_peer),"receiver inventory");
        p=odd;p[7]=static_cast<std::uint8_t>(raw);seal(p);
        check(inspect_sacp(p).status==(raw<=2?decoded:SacpFrameStatus::unsupported_peer),"sender inventory");
        p=odd;p[8]=static_cast<std::uint8_t>(raw);seal(p);
        check(inspect_sacp(p).status==(raw<=1?decoded:SacpFrameStatus::unsupported_attribute),"attribute inventory");
    }
    for(auto seq:{0U,1U,65534U,65535U}){
        p=odd;p[9]=static_cast<std::uint8_t>(seq&255U);p[10]=static_cast<std::uint8_t>(seq>>8U);seal(p);
        auto const r=inspect_sacp(p);
        check(r.status==decoded&&r.header&&r.header->sequence==seq,"sequence is raw wire identity");
    }
    p=odd;p[8]=0;seal(p);
    auto r=inspect_sacp(p);
    check(r.header&&r.header->attribute==SacpAttribute::request,"request distinct from ack");
    std::array<std::uint8_t,sacp_frame_cap+1> large{};
    for(auto length:{0U,7U,8U,9U,1023U,1024U,1025U,65535U}){
        auto bytes=std::span(large).first(length>=8U&&length<=1025U?length+7U:15U);
        for(auto& b:bytes)b=0xff;
        bytes[0]=0xaa;bytes[1]=0x55;bytes[2]=static_cast<std::uint8_t>(length&255U);
        bytes[3]=static_cast<std::uint8_t>(length>>8U);bytes[4]=1;bytes[5]=0;
        bytes[7]=1;bytes[8]=1;seal(bytes);
        auto const out=inspect_sacp(bytes);
        bool const valid=length>=8U&&length<=1024U;
        check(out.status==(valid?decoded:SacpFrameStatus::length_outside_policy),"length policy");
        check(valid?(out.header&&out.header->payload_size==length-8U):!out.header,"bounded result");
    }
    std::printf("THERMION_SACP_FRAME_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
