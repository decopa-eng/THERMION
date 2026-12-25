#include "snapmaker_bed.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,71,72,73,74};
constexpr BedScope j1{session,SnapmakerFamily::j1,BedLayout::j1_single,Evidence::verified,5,{0,0}};
constexpr BedScope artisan{session,SnapmakerFamily::artisan,BedLayout::artisan_single,Evidence::verified,5,{0,0}};
constexpr BedScope dual{session,SnapmakerFamily::artisan,BedLayout::artisan_dual,Evidence::verified,5,{0,1}};
constexpr BedEnvelope envelope{session,Evidence::verified,Evidence::verified,0};
constexpr std::array<std::uint8_t,9> single{5,1,0,0x23,0x62,0,0,0xff,0xff};
constexpr std::array<std::uint8_t,17> two{5,2,0,0,0,0,0,0,0,1,0x1e,0xfb,0xff,0xff,0,0x80,7};
constexpr auto decoded=BedResult::decoded;
constexpr auto malformed=BedResult::malformed;
bool empty(BedObservation const& o){
    return o.count==0&&o.zones==std::array<BedZone,2>{}&&!o.reported_mode;
}
template<class T> concept HasChamber=requires(T t){t.chamber_millicelsius;};
template<class T> concept HasJob=requires(T t){t.job;};
}
int main(){
    static_assert(!HasChamber<BedObservation> && !HasJob<BedObservation>);
    auto r=decode_bed(j1,envelope,single);
    check(r.result==decoded&&r.count==1&&r.zones[0]==BedZone{0,25123,-1}&&!r.reported_mode,"J1 signed target");
    r=decode_bed(artisan,envelope,single);
    check(r.result==decoded&&r.count==1&&r.zones[0]==BedZone{0,25123,65535}&&!r.reported_mode,"Artisan unsigned target");
    r=decode_bed(dual,envelope,two);
    check(r.result==decoded&&r.count==2&&r.zones[0]==BedZone{0,0,0}&&
          r.zones[1]==BedZone{1,-1250,32768}&&r.reported_mode==7,"two bed zones not chamber");
    auto reversed=two;
    for(std::size_t i=0;i<7;++i){reversed[2+i]=two[9+i];reversed[9+i]=two[2+i];}
    check(decode_bed(dual,envelope,reversed).zones==r.zones,"zone identity independent of order");
    for(std::size_t n=0;n<two.size();++n){
        r=decode_bed(dual,envelope,std::span(two).first(n));
        check(r.result==malformed&&empty(r),"every dual truncation");
    }
    for(std::size_t n=0;n<single.size();++n){
        r=decode_bed(j1,envelope,std::span(single).first(n));
        check(r.result==malformed&&empty(r),"every single truncation");
    }
    std::array<std::uint8_t,18> extra{};
    check(decode_bed(dual,envelope,extra).result==malformed,"trailing data");
    check(decode_bed(j1,envelope,two).result==malformed,"J1 cannot accept dual");
    check(decode_bed(dual,envelope,single).result==malformed,"dual requires complete body");
    for(unsigned raw=0;raw<256;++raw){
        auto p=single;p[1]=static_cast<std::uint8_t>(raw);
        check((decode_bed(j1,envelope,p).result==decoded)==(raw==1),"single count");
        auto q=two;q[1]=static_cast<std::uint8_t>(raw);
        check((decode_bed(dual,envelope,q).result==decoded)==(raw==2),"dual count");
        q=two;q[9]=static_cast<std::uint8_t>(raw);
        r=decode_bed(dual,envelope,q);
        check((r.result==decoded)==(raw==1),"duplicate or unknown zone rejected");
        if(raw!=1)check(empty(r),"no partial observation");
        auto e=envelope;e.result=static_cast<std::uint8_t>(raw);
        r=decode_bed(j1,e,single);
        check(r.result==(raw==0?decoded:BedResult::remote_error),"closed result code");
        if(raw!=0)check(empty(r),"remote error no data");
        auto s=j1;s.family=static_cast<SnapmakerFamily>(raw);
        check((decode_bed(s,envelope,single).result==decoded)==(s.family==SnapmakerFamily::j1),"closed family");
        s=j1;s.layout=static_cast<BedLayout>(raw);
        check((decode_bed(s,envelope,single).result==decoded)==(s.layout==BedLayout::j1_single),"closed layout");
    }
    for(auto word:{0U,1U,32767U,32768U,65535U}){
        auto p=single;p[7]=static_cast<std::uint8_t>(word);p[8]=static_cast<std::uint8_t>(word>>8U);
        auto const signed_expected=static_cast<std::int32_t>(word)-(word>=32768U?65536:0);
        check(decode_bed(j1,envelope,p).zones[0].reported_target_celsius==signed_expected,"signed boundary");
        check(decode_bed(artisan,envelope,p).zones[0].reported_target_celsius==static_cast<std::int32_t>(word),"unsigned boundary");
    }
    auto p=single;p[3]=0;p[4]=0;p[5]=0;p[6]=0x80;
    check(decode_bed(j1,envelope,p).zones[0].reported_current_millicelsius==std::numeric_limits<std::int32_t>::min(),"minimum current");
    p[3]=0xff;p[4]=0xff;p[5]=0xff;p[6]=0x7f;
    check(decode_bed(j1,envelope,p).zones[0].reported_current_millicelsius==std::numeric_limits<std::int32_t>::max(),"maximum current");
    p=single;p[0]=6;check(decode_bed(j1,envelope,p).result==malformed,"wrong module");
    auto s=dual;s.zone_ids={1,1};check(decode_bed(s,envelope,two).result==BedResult::invalid_scope,"invalid qualified zone inventory");
    s=j1;s.zone_ids[0]=1;check(decode_bed(s,envelope,single).result==BedResult::invalid_scope,"J1 zone zero only");
    auto e=envelope;e.session.generation=2;check(decode_bed(j1,e,single).result==BedResult::scope_mismatch,"wrong session");
    e=envelope;e.integrity=Evidence::unknown;check(decode_bed(j1,e,single).result==BedResult::unverified,"missing integrity");
    e=envelope;e.correlated=Evidence::rejected;check(decode_bed(j1,e,single).result==BedResult::unverified,"missing correlation");
    s=j1;s.qualified=Evidence::unknown;check(decode_bed(s,envelope,single).result==BedResult::invalid_scope,"missing qualification");
    s=j1;s.session.peer=0;check(decode_bed(s,envelope,single).result==BedResult::invalid_scope,"missing peer");
    std::printf("THERMION_SNAPMAKER_BED_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
