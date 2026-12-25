#include "update_checkpoint.hpp"
#include <algorithm>

namespace thm::update_mock {
namespace {
constexpr std::array<std::uint8_t,4> magic{0x54,0x48,0x4d,0x43};
constexpr std::size_t checksum_offset=checkpoint_bytes-4;
constexpr bool valid_image(ImageIdentity const& i) noexcept {
    auto const& t=i.target;
    return i.kind==ImageKind::application&&t.board&&t.layout&&t.boot&&t.security&&
        i.size&&std::any_of(i.digest.begin(),i.digest.end(),[](auto b){return b!=0;});
}
constexpr bool valid(Checkpoint const& c) noexcept {
    if(!c.request.generation||!valid_image(c.request.image)||!valid_image(c.prior)||
       c.request.image.target!=c.prior.target||c.request.image==c.prior)return false;
    switch(c.phase){
        case Phase::compatible:return c.sequence==0;
        case Phase::transfer_observed:return c.sequence==1;
        case Phase::selection_observed:return c.sequence==2;
        case Phase::running_observed:return c.sequence==3;
        case Phase::validation_observed:return c.sequence==4;
        case Phase::confirmation_observed:return c.sequence==5;
        case Phase::recovery_required:
        case Phase::prior_running_observed:return c.sequence<=4;
        default:return false;
    }
}
// CRC-32/ISO-HDLC, accidental corruption detection only.
std::uint32_t crc(std::span<std::uint8_t const> bytes) noexcept {
    std::uint32_t value=0xffffffffU;
    for(auto byte:bytes){
        value^=byte;
        for(unsigned bit=0;bit<8;++bit)
            value=(value>>1)^((value&1U)?0xedb88320U:0U);
    }
    return value^0xffffffffU;
}
void put64(CheckpointBytes& b,std::size_t& pos,std::uint64_t v) noexcept {
    for(unsigned n=0;n<8;++n)b[pos++]=static_cast<std::uint8_t>(v>>(n*8U));
}
std::uint64_t get64(std::span<std::uint8_t const> b,std::size_t& pos) noexcept {
    std::uint64_t v{};
    for(unsigned n=0;n<8;++n)v|=std::uint64_t{b[pos++]}<<(n*8U);
    return v;
}
void put_image(CheckpointBytes& b,std::size_t& pos,ImageIdentity const& i) noexcept {
    b[pos++]=static_cast<std::uint8_t>(i.kind);
    for(auto v:{i.target.board,i.target.layout,i.target.boot,i.target.security,i.size})put64(b,pos,v);
    for(auto v:i.digest)b[pos++]=v;
}
void get_image(std::span<std::uint8_t const> b,std::size_t& pos,ImageIdentity& i) noexcept {
    i.kind=static_cast<ImageKind>(b[pos++]);
    i.target.board=get64(b,pos);i.target.layout=get64(b,pos);
    i.target.boot=get64(b,pos);i.target.security=get64(b,pos);
    i.size=get64(b,pos);
    for(auto& v:i.digest)v=b[pos++];
}
static_assert(checksum_offset==8+8+2*(1+5*8+32));
}
std::optional<CheckpointBytes> encode_checkpoint(Checkpoint const& c) noexcept {
    if(!valid(c))return std::nullopt;
    std::optional<CheckpointBytes> result{std::in_place};
    auto& b=*result;
    std::copy(magic.begin(),magic.end(),b.begin());
    b[4]=checkpoint_revision;
    b[5]=static_cast<std::uint8_t>(c.phase);
    b[6]=static_cast<std::uint8_t>(c.sequence);
    // byte 7 reserved, must stay zero.
    std::size_t pos=8;
    put64(b,pos,c.request.generation);
    put_image(b,pos,c.request.image);put_image(b,pos,c.prior);
    if(pos!=checksum_offset)return std::nullopt;
    auto const sum=crc(std::span<std::uint8_t const>(b).first(checksum_offset));
    for(unsigned n=0;n<4;++n)b[pos++]=static_cast<std::uint8_t>(sum>>(n*8U));
    return result;
}
std::optional<Checkpoint> decode_checkpoint(std::span<std::uint8_t const> b) noexcept {
    if(b.size()!=checkpoint_bytes||!std::equal(magic.begin(),magic.end(),b.begin())||
       b[4]!=checkpoint_revision||b[7]!=0)return std::nullopt;
    std::uint32_t expected{};
    for(unsigned n=0;n<4;++n)expected|=std::uint32_t{b[checksum_offset+n]}<<(n*8U);
    if(crc(b.first(checksum_offset))!=expected)return std::nullopt;
    std::optional<Checkpoint> result{std::in_place};
    auto& c=*result;
    c.phase=static_cast<Phase>(b[5]);c.sequence=b[6];
    std::size_t pos=8;
    c.request.generation=get64(b,pos);
    get_image(b,pos,c.request.image);get_image(b,pos,c.prior);
    if(pos!=checksum_offset||!valid(c))return std::nullopt;
    return result;
}
RestartDisposition inspect_restart(std::span<std::uint8_t const> b) noexcept {
    return decode_checkpoint(b)?RestartDisposition::fresh_reconciliation_required:
        RestartDisposition::unknown_record;
}
}
