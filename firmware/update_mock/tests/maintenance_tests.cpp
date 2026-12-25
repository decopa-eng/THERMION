#include "update_maintenance.hpp"
#include <cstdio>
#include <limits>

using namespace thm::update_mock;
namespace {
unsigned checks{},failures{};
void check(bool value,char const* label){
    ++checks;
    if(!value){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr Digest digest(){Digest d{};d[0]=1;return d;}
constexpr MaintenanceScope scope{{7,{ImageKind::application,{11,12,13,14},64,digest()}},41,51};
constexpr MaintenanceContext context{scope,10,6,Finding::verified};
constexpr MaintenanceEvidence evidence{scope,9,11,Finding::verified};
constexpr MaintenanceInputs inputs{evidence,evidence,evidence,evidence,evidence};
constexpr auto ok=MaintenanceResult::fixture_conditions_observed;
constexpr std::array members{&MaintenanceInputs::stopped,&MaintenanceInputs::heat_revoked,
    &MaintenanceInputs::thermal_safe,&MaintenanceInputs::storage_exclusive,&MaintenanceInputs::config_compatible};
}
int main(){
    check(assess_maintenance(context,inputs)==ok,"all conditions observed");
    // Exhaust every combination of five independent findings and generation floor.
    for(unsigned mask=0;mask<64;++mask){
        auto c=context;auto in=inputs;
        if(mask&32U)c.generation_floor=7;
        for(std::size_t n=0;n<members.size();++n)
            if(mask&(1U<<n))(in.*members[n]).finding=Finding::rejected;
        check((assess_maintenance(c,in)==ok)==(mask==0),"all independent conditions mandatory");
    }
    for(auto member:members){
        for(unsigned value=0;value<256;++value){
            auto in=inputs;(in.*member).finding=static_cast<Finding>(value);
            check((assess_maintenance(context,in)==ok)==(value==1),"closed finding inventory");
        }
        for(unsigned mutation=0;mutation<10;++mutation){
            auto in=inputs;auto& s=(in.*member).bound;
            switch(mutation){
                case 0:s.request.generation=6;break;
                case 1:s.request.image.kind=ImageKind::full_image;break;
                case 2:s.request.image.target.board=21;break;
                case 3:s.request.image.target.layout=22;break;
                case 4:s.request.image.target.boot=23;break;
                case 5:s.request.image.target.security=24;break;
                case 6:s.request.image.size=63;break;
                case 7:s.request.image.digest[31]=1;break;
                case 8:s.boot_epoch=40;break;
                case 9:s.maintenance_epoch=50;break;
            }
            check(assess_maintenance(context,in)==MaintenanceResult::evidence_scope_mismatch,"exact scope binding");
        }
        for(unsigned mutation=0;mutation<5;++mutation){
            auto in=inputs;auto& e=in.*member;
            switch(mutation){
                case 0:e.observed_at=11;break;
                case 1:e.valid_until=10;break;
                case 2:e.valid_until=9;break;
                case 3:e.valid_until=0;break;
                case 4:e.observed_at=12;e.valid_until=11;break;
            }
            check(assess_maintenance(context,in)==MaintenanceResult::evidence_time_invalid,"invalid interval");
        }
    }
    for(unsigned value=0;value<256;++value){
        auto c=context;c.floor_evidence=static_cast<Finding>(value);
        check((assess_maintenance(c,inputs)==ok)==(value==1),"closed floor inventory");
    }
    auto c=context;c.generation_floor.reset();
    check(assess_maintenance(c,inputs)==MaintenanceResult::generation_unavailable,"missing floor");
    c=context;c.generation_floor=0;
    check(assess_maintenance(c,inputs)==ok,"explicit verified zero floor");
    c.generation_floor=7;
    check(assess_maintenance(c,inputs)==MaintenanceResult::stale_generation,"same generation");
    c.generation_floor=8;
    check(assess_maintenance(c,inputs)==MaintenanceResult::stale_generation,"older request");
    c.generation_floor=std::numeric_limits<std::uint64_t>::max();
    check(assess_maintenance(c,inputs)==MaintenanceResult::stale_generation,"exhausted generation");
    for(unsigned mode=0;mode<10;++mode){
        c=context;auto& s=c.scope;
        switch(mode){
            case 0:s.boot_epoch=0;break;
            case 1:s.maintenance_epoch=0;break;
            case 2:s.request.generation=0;break;
            case 3:s.request.image.kind=ImageKind::full_image;break;
            case 4:s.request.image.target.board=0;break;
            case 5:s.request.image.target.layout=0;break;
            case 6:s.request.image.target.boot=0;break;
            case 7:s.request.image.target.security=0;break;
            case 8:s.request.image.size=0;break;
            case 9:s.request.image.digest={};break;
        }
        check(assess_maintenance(c,inputs)==MaintenanceResult::invalid_scope,"unknown scope");
    }
    c=context;c.now=9;
    check(assess_maintenance(c,inputs)==ok,"inclusive observation tick");
    c.now=8;
    check(assess_maintenance(c,inputs)==MaintenanceResult::evidence_time_invalid,"future observation");
    c.now=11;
    check(assess_maintenance(c,inputs)==MaintenanceResult::evidence_time_invalid,"exclusive expiry");
    c=context;c.now=std::numeric_limits<std::uint64_t>::max()-1;
    auto in=inputs;
    for(auto member:members){(in.*member).observed_at=c.now;(in.*member).valid_until=c.now+1;}
    check(assess_maintenance(c,in)==ok,"maximum time boundary");
    ++c.now;
    check(assess_maintenance(c,in)==MaintenanceResult::evidence_time_invalid,"no time wrap");
    std::printf("THERMION_UPDATE_MAINTENANCE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
