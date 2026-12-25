#include "update_checkpoint.hpp"
#include <cstdio>
#include <limits>

using namespace thm::update_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){
    ++checks;
    if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr TargetIdentity target{11,12,13,14};
constexpr Digest digest(std::uint8_t b){Digest d{};d[0]=b;return d;}
constexpr Request request{7,{ImageKind::application,target,64,digest(1)}};
constexpr ImageIdentity prior{ImageKind::application,target,32,digest(2)};
constexpr auto unknown=RestartDisposition::unknown_record;
constexpr auto reconcile=RestartDisposition::fresh_reconciliation_required;
// Independent tableless MSB-first equivalent via reflected input/output bits.
std::uint32_t reference_crc(std::span<std::uint8_t const> bytes){
    std::uint32_t r=0xffffffffU;
    for(auto b:bytes)for(unsigned bit=0;bit<8;++bit){
        bool const mix=((r>>31)&1U)!=((std::uint32_t{b}>>bit)&1U);
        r=(r<<1)^(mix?0x04c11db7U:0U);
    }
    std::uint32_t reflected{};
    for(unsigned bit=0;bit<32;++bit)reflected|=((r>>bit)&1U)<<(31U-bit);
    return reflected^0xffffffffU;
}
void reseal(CheckpointBytes& bytes){
    auto const sum=reference_crc(std::span<std::uint8_t const>(bytes).first(checkpoint_bytes-4));
    for(unsigned n=0;n<4;++n)bytes[checkpoint_bytes-4+n]=static_cast<std::uint8_t>(sum>>(8U*n));
}
constexpr std::array phases{Phase::compatible,Phase::transfer_observed,Phase::selection_observed,
    Phase::running_observed,Phase::validation_observed,Phase::confirmation_observed};
constexpr std::array kinds{EventKind::transfer,EventKind::selection,EventKind::running,
    EventKind::validation,EventKind::confirmation};
}
int main(){
    Checkpoint const initial{request,prior,Phase::compatible,0};
    auto bytes=encode_checkpoint(initial);
    check(bytes.has_value(),"initial encoding");
    if(!bytes)return 1;
    check(decode_checkpoint(*bytes)==initial,"initial round trip");
    check(inspect_restart(*bytes)==reconcile,"no automatic resume");
    auto sealed=*bytes;reseal(sealed);check(sealed==*bytes,"independent CRC");
    check((*bytes)[0]==0x54&&(*bytes)[4]==1&&(*bytes)[5]==1&&(*bytes)[6]==0&&
          (*bytes)[7]==0&&(*bytes)[8]==7&&(*bytes)[16]==1&&(*bytes)[89]==1,"fixed wire offsets");
    for(std::size_t n=0;n<bytes->size();++n){
        auto truncated=std::span<std::uint8_t const>(*bytes).first(n);
        check(!decode_checkpoint(truncated)&&inspect_restart(truncated)==unknown,"every torn prefix");
        for(unsigned bit=0;bit<8;++bit){
            auto corrupt=*bytes;
            corrupt[n]^=static_cast<std::uint8_t>(1U<<bit);
            check(!decode_checkpoint(corrupt)&&inspect_restart(corrupt)==unknown,"every single bit flip");
        }
    }
    std::array<std::uint8_t,checkpoint_bytes+1> oversized{};
    check(!decode_checkpoint(oversized)&&inspect_restart(oversized)==unknown,"oversized record");
    for(unsigned phase=0;phase<256;++phase)for(unsigned sequence=0;sequence<256;++sequence){
        auto c=initial;c.phase=static_cast<Phase>(phase);c.sequence=sequence;
        bool expected=false;
        for(std::size_t n=0;n<phases.size();++n)if(c.phase==phases[n]&&sequence==n)expected=true;
        if((c.phase==Phase::recovery_required||c.phase==Phase::prior_running_observed)&&sequence<=4)expected=true;
        auto encoded=encode_checkpoint(c);
        check(encoded.has_value()==expected,"closed phase and sequence");
        auto raw=*bytes;raw[5]=static_cast<std::uint8_t>(phase);raw[6]=static_cast<std::uint8_t>(sequence);reseal(raw);
        check(decode_checkpoint(raw).has_value()==expected,"semantic validation after valid CRC");
        if(expected){
            check(decode_checkpoint(raw)==c&&inspect_restart(raw)==reconcile,"valid historical record only");
            check(encoded&&*encoded==raw,"exact independently resealed wire bytes");
        }
    }
    for(auto offset:{std::size_t{0},std::size_t{4},std::size_t{7}}){
        auto raw=*bytes;raw[offset]^=1U;reseal(raw);
        check(!decode_checkpoint(raw),"invalid header despite CRC");
    }
    for(unsigned mode=0;mode<9;++mode){
        auto c=initial;
        switch(mode){
            case 0:c.request.generation=0;break;
            case 1:c.request.image.kind=ImageKind::full_image;break;
            case 2:c.request.image.target.board=0;break;
            case 3:c.request.image.size=0;break;
            case 4:c.request.image.digest={};break;
            case 5:c.prior.target.layout=22;break;
            case 6:c.prior.digest={};break;
            case 7:c.prior=c.request.image;break;
            case 8:c.sequence=std::numeric_limits<std::uint64_t>::max();break;
        }
        check(!encode_checkpoint(c),"invalid typed record");
    }
    auto wide=initial;wide.request.generation=std::numeric_limits<std::uint64_t>::max();
    wide.request.image.size=wide.request.generation;
    wide.request.image.target.board=wide.request.generation;
    wide.prior.target=wide.request.image.target;
    auto encoded=encode_checkpoint(wide);
    check(encoded&&decode_checkpoint(*encoded)==wide,"full width fields");
    // Every actual lifecycle checkpoint still requires fresh reconciliation.
    Lifecycle l;
    constexpr Context context{target,ImageKind::application,64,Finding::verified};
    constexpr Observation evidence{Finding::verified,request};
    constexpr PriorObservation old{request,Finding::verified,prior};
    check(l.begin(request,context,evidence,evidence,old)==Result::observed,"lifecycle begin");
    for(std::size_t n=0;n<phases.size();++n){
        auto const v=l.view();
        check(v.request==request&&v.phase==phases[n],"lifecycle identity");
        auto const record=encode_checkpoint({request,prior,v.phase,v.last_sequence});
        check(record&&inspect_restart(*record)==reconcile,"never trust recorded confirmation");
        if(n<kinds.size()){
            Event e{request,n+1,kinds[n],Finding::verified,{}};
            if(e.kind==EventKind::running)e.running=request.image;
            check(l.record(e)==Result::observed,"lifecycle transition");
        }
    }
    std::printf("THERMION_UPDATE_CHECKPOINT_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
