#include "update_lifecycle.hpp"
#include <array>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace thm::update_mock;
namespace {
unsigned checks{},failures{};
void check(bool value,char const* label){
    ++checks;
    if(!value){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr TargetIdentity target{11,12,13,14};
constexpr Digest digest(std::uint8_t b){Digest d{};d[0]=b;return d;}
constexpr Request request{7,{ImageKind::application,target,64,digest(1)}};
constexpr Context context{target,ImageKind::application,64,Finding::verified};
constexpr Observation evidence{Finding::verified,request};
constexpr PriorObservation prior{request,Finding::verified,{ImageKind::application,target,32,digest(2)}};
constexpr auto ok=Result::observed;
constexpr std::array kinds{EventKind::transfer,EventKind::selection,EventKind::running,EventKind::validation,EventKind::confirmation};
constexpr std::array phases{Phase::compatible,Phase::transfer_observed,Phase::selection_observed,Phase::running_observed,Phase::validation_observed,Phase::confirmation_observed};
bool start(Lifecycle& l){return l.begin(request,context,evidence,evidence,prior)==ok;}
Event event(std::size_t index,EventKind kind){
    Event e{request,index+1,kind,Finding::verified,{}};
    if(kind==EventKind::running)e.running=request.image;
    return e;
}
bool prefix(Lifecycle& l,std::size_t count){
    if(!start(l))return false;
    for(std::size_t n=0;n<count;++n)
        if(l.record(event(n,kinds[n]))!=ok)return false;
    return l.view().phase==phases[count]&&l.view().last_sequence==count;
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<Lifecycle>);
    Lifecycle good;
    check(good.view().phase==Phase::idle&&!good.view().request,"idle");
    check(good.record(event(0,kinds[0]))==Result::ignored,"idle event");
    good.interrupt();check(good.view().phase==Phase::idle,"idle interruption");
    check(good.observe_prior(prior)==Result::ignored,"idle recovery");
    check(start(good),"start");
    check(good.begin(request,context,evidence,evidence,prior)==Result::ignored,"repeat begin");
    for(std::size_t n=0;n<kinds.size();++n){
        check(good.record(event(n,kinds[n]))==ok,"ordered event");
        check(good.view().phase==phases[n+1]&&good.view().last_sequence==n+1&&good.view().request==request,"ordered view");
    }
    good.interrupt();check(good.view().phase==Phase::confirmation_observed,"terminal immutable");
    check(good.record(event(4,kinds[4]))==Result::ignored&&good.observe_prior(prior)==Result::ignored,"terminal replay");
    check(good.begin(request,context,evidence,evidence,prior)==Result::ignored,"one shot terminal");
    // Exhaust all length-five sequences of the five event types.
    unsigned confirmed{};
    for(unsigned code=0;code<3125;++code){
        Lifecycle l;check(start(l),"matrix start");
        auto value=code;bool ordered=true;
        for(std::size_t n=0;n<kinds.size();++n){
            auto const index=static_cast<std::size_t>(value%5U);value/=5U;
            auto const result=l.record(event(n,kinds[index]));
            if(ordered&&index==n){
                check(result==ok&&l.view().phase==phases[n+1]&&l.view().last_sequence==n+1,"matrix valid prefix");
            }else if(ordered){
                ordered=false;
                check(result==Result::recovery_required&&l.view().phase==Phase::recovery_required&&l.view().last_sequence==n,"matrix invalid transition");
            }else{
                check(result==Result::ignored&&l.view().phase==Phase::recovery_required,"matrix retired");
            }
        }
        check((l.view().phase==Phase::confirmation_observed)==ordered,"matrix terminal");
        if(ordered)++confirmed;
    }
    check(confirmed==1,"one exact sequence");
    for(std::size_t n=0;n<kinds.size();++n){
        Lifecycle l;check(prefix(l,n),"interrupt prefix");
        l.interrupt();l.interrupt();
        check(l.view().phase==Phase::recovery_required&&l.view().last_sequence==n,"interruption no progress");
        check(l.record(event(n,kinds[n]))==Result::ignored,"late event");
        check(l.begin(request,context,evidence,evidence,prior)==Result::ignored,"no restart");
        auto wrong=prior;wrong.running=request.image;
        check(l.observe_prior(wrong)==Result::rejected,"candidate not prior");
        wrong=prior;wrong.finding=Finding::unknown;
        check(l.observe_prior(wrong)==Result::rejected,"unverified recovery");
        wrong=prior;wrong.bound.generation=8;
        check(l.observe_prior(wrong)==Result::rejected,"wrong recovery identity");
        check(l.observe_prior(prior)==ok&&l.view().phase==Phase::prior_running_observed,"prior running observed");
        check(l.observe_prior(prior)==Result::ignored&&l.record(event(n,kinds[n]))==Result::ignored,"recovery terminal");
        check(l.begin(request,context,evidence,evidence,prior)==Result::ignored,"no reuse");
    }
    for(std::size_t n=0;n<kinds.size();++n){
        for(unsigned mode=0;mode<8;++mode){
            Lifecycle l;check(prefix(l,n),"mutation prefix");
            auto e=event(n,kinds[n]);
            switch(mode){
                case 0:e.sequence=0;break;
                case 1:e.sequence+=1;break;
                case 2:e.sequence=std::numeric_limits<std::uint64_t>::max();break;
                case 3:e.bound.generation=8;break;
                case 4:e.bound.image.digest[0]=9;break;
                case 5:e.finding=Finding::unknown;break;
                case 6:e.kind=static_cast<EventKind>(255);break;
                case 7:if(e.running)e.running=prior.running;else e.running=request.image;break;
            }
            check(l.record(e)==Result::recovery_required&&l.view().last_sequence==n,"mutation fail closed");
        }
        Lifecycle l;check(prefix(l,n),"stale prefix");
        auto e=event(n,kinds[n]);e.bound.generation=6;
        check(l.record(e)==Result::ignored&&l.view().phase==phases[n],"older attempt ignored");
        check(l.record(event(n,kinds[n]))==ok,"valid after older attempt");
    }
    for(unsigned mode=0;mode<8;++mode){
        auto p=prior;
        switch(mode){
            case 0:p.bound.generation=8;break;
            case 1:p.finding=Finding::rejected;break;
            case 2:p.running.kind=ImageKind::full_image;break;
            case 3:p.running.target.layout=22;break;
            case 4:p.running.size=0;break;
            case 5:p.running.size=65;break;
            case 6:p.running.digest={};break;
            case 7:p.running=request.image;break;
        }
        Lifecycle l;
        check(l.begin(request,context,evidence,evidence,p)==Result::rejected&&l.view().phase==Phase::idle,"invalid prior");
    }
    Lifecycle invalid;auto a=evidence;a.finding=Finding::unknown;
    check(invalid.begin(request,context,evidence,a,prior)==Result::rejected,"assessment required");
    auto r=request;r.image.kind=ImageKind::full_image;
    auto c=context;c.expected_kind=r.image.kind;Observation f{Finding::verified,r};
    auto p=prior;p.bound=r;
    check(invalid.begin(r,c,f,f,p)==Result::rejected,"full image lifecycle excluded");
    std::printf("THERMION_UPDATE_LIFECYCLE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
