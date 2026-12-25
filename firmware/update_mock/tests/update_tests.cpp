#include "update_contracts.hpp"
#include <cstdio>
#include <limits>

using namespace thm::update_mock;
namespace {
unsigned checks{},failures{};
void check(bool value,char const* label){
    ++checks;
    if(!value){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr TargetIdentity target{11,12,13,14};
constexpr Digest digest(){Digest d{};d[0]=1;d[31]=255;return d;}
constexpr Request request{1,{ImageKind::application,target,64,digest()}};
constexpr Context context{target,ImageKind::application,64,Finding::verified};
constexpr Observation evidence{Finding::verified,request};
constexpr auto ok=Assessment::fixture_compatible;
}
int main(){
    check(assess(request,context,evidence,evidence)==ok,"exact fixture");
    for(unsigned mask=0;mask<4096;++mask){
        auto r=request;auto c=context;auto i=evidence;auto a=evidence;
        if(mask&1U)r.generation=0;
        if(mask&2U)r.image.digest={};
        if(mask&4U)c.target_evidence=Finding::unknown;
        if(mask&8U)c.expected_kind=ImageKind::full_image;
        if(mask&16U)c.target.board=21;
        if(mask&32U)c.target.layout=22;
        if(mask&64U)c.target.boot=23;
        if(mask&128U)c.target.security=24;
        if(mask&256U)c.capacity=63;
        if(mask&512U)i.finding=Finding::rejected;
        if(mask&1024U)a.finding=Finding::unknown;
        if(mask&2048U)a.bound.generation=2;
        check((assess(r,c,i,a)==ok)==(mask==0),"all conditions mandatory");
    }
    // Every identity field must be bound independently by both observations.
    for(unsigned field=0;field<8;++field){
        auto stale=evidence;
        switch(field){
            case 0:stale.bound.generation=2;break;
            case 1:stale.bound.image.kind=ImageKind::full_image;break;
            case 2:stale.bound.image.target.board=21;break;
            case 3:stale.bound.image.target.layout=22;break;
            case 4:stale.bound.image.target.boot=23;break;
            case 5:stale.bound.image.target.security=24;break;
            case 6:stale.bound.image.size=63;break;
            case 7:stale.bound.image.digest[31]=0;break;
        }
        check(assess(request,context,stale,evidence)==Assessment::integrity_mismatch,"stale integrity binding");
        check(assess(request,context,evidence,stale)==Assessment::authorization_mismatch,"stale authorization binding");
    }
    for(unsigned value=0;value<256;++value){
        auto r=request;auto c=context;auto i=evidence;auto a=evidence;
        auto const kind=static_cast<ImageKind>(value);
        r.image.kind=kind;c.expected_kind=kind;i.bound=r;a.bound=r;
        check((assess(r,c,i,a)==ok)==(kind==ImageKind::application||kind==ImageKind::full_image),
              "closed image kind inventory");
        auto const finding=static_cast<Finding>(value);
        i=evidence;i.finding=finding;
        check((assess(request,context,i,evidence)==ok)==(finding==Finding::verified),"closed integrity inventory");
        a=evidence;a.finding=finding;
        check((assess(request,context,evidence,a)==ok)==(finding==Finding::verified),"closed authorization inventory");
        c=context;c.target_evidence=finding;
        check((assess(request,c,evidence,evidence)==ok)==(finding==Finding::verified),"closed target inventory");
    }
    for(auto size:{std::uint64_t{0},std::uint64_t{1},std::uint64_t{63},std::uint64_t{64},
                  std::uint64_t{65},std::numeric_limits<std::uint64_t>::max()}){
        auto r=request;r.image.size=size;Observation e{Finding::verified,r};
        check((assess(r,context,e,e)==ok)==(size>0&&size<=64),"size bounds");
    }
    for(unsigned field=0;field<4;++field){
        auto r=request;auto c=context;
        switch(field){
            case 0:r.image.target.board=0;break;
            case 1:r.image.target.layout=0;break;
            case 2:r.image.target.boot=0;break;
            case 3:r.image.target.security=0;break;
        }
        c.target=r.image.target;Observation e{Finding::verified,r};
        check(assess(r,c,e,e)==Assessment::invalid_request,"unknown request target");
        check(assess(request,c,evidence,evidence)==Assessment::unknown_context,"unknown context target");
    }
    auto c=context;c.capacity=0;
    check(assess(request,c,evidence,evidence)==Assessment::unknown_context,"unknown capacity");
    auto r=request;r.image.size=std::numeric_limits<std::uint64_t>::max();
    c=context;c.capacity=r.image.size;Observation e{Finding::verified,r};
    check(assess(r,c,e,e)==ok,"no overflow at maximum abstract size");
    std::printf("THERMION_UPDATE_MOCK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
