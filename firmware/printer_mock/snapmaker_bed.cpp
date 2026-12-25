#include "snapmaker_bed.hpp"
#include <bit>

namespace thm::printer_mock {
namespace {
BedObservation fail(BedResult r) noexcept {return {r,0,{},{}};}
std::uint32_t le32(std::span<std::uint8_t const> b) noexcept {
    std::uint32_t value{};
    for(unsigned n=0;n<4;++n)value|=std::uint32_t{b[n]}<<(8U*n);
    return value;
}
std::uint16_t le16(std::span<std::uint8_t const> b) noexcept {
    return static_cast<std::uint16_t>(std::uint16_t{b[0]}|(std::uint16_t{b[1]}<<8U));
}
}
BedObservation decode_bed(BedScope const& s,BedEnvelope const& e,
                          std::span<std::uint8_t const> body) noexcept {
    auto const& id=s.session;
    bool const j1=s.family==SnapmakerFamily::j1&&s.layout==BedLayout::j1_single;
    bool const artisan=s.family==SnapmakerFamily::artisan&&
        (s.layout==BedLayout::artisan_single||s.layout==BedLayout::artisan_dual);
    bool const dual=s.layout==BedLayout::artisan_dual;
    if(!id.generation||!id.provider||!id.peer||!id.model||!id.firmware||
       s.qualified!=Evidence::verified||(!j1&&!artisan)||
       (j1&&s.zone_ids[0]!=0)||(dual&&s.zone_ids[0]==s.zone_ids[1]))
        return fail(BedResult::invalid_scope);
    if(e.session!=id)return fail(BedResult::scope_mismatch);
    if(e.integrity!=Evidence::verified||e.correlated!=Evidence::verified)
        return fail(BedResult::unverified);
    if(e.result!=0)return fail(BedResult::remote_error);
    std::size_t const count=dual?2U:1U;
    std::size_t const size=2+7*count+(dual?1U:0U);
    if(body.size()!=size||body[0]!=s.module_key||body[1]!=count)
        return fail(BedResult::malformed);
    BedObservation out{BedResult::decoded,static_cast<std::uint8_t>(count),{},{}};
    std::array<bool,2> seen{};
    for(std::size_t n=0;n<count;++n){
        auto const zone=body.subspan(2+7*n,7);
        std::size_t index=count;
        for(std::size_t i=0;i<count;++i)if(zone[0]==s.zone_ids[i])index=i;
        if(index==count||seen[index])return fail(BedResult::malformed);
        seen[index]=true;
        auto const target=le16(zone.subspan(5,2));
        out.zones[index]={zone[0],std::bit_cast<std::int32_t>(le32(zone.subspan(1,4))),
            j1?static_cast<std::int32_t>(std::bit_cast<std::int16_t>(target)):
               static_cast<std::int32_t>(target)};
    }
    if(dual)out.reported_mode=body.back();
    return out;
}
}
