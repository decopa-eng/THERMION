#include "web_transfer.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
static_assert(!std::is_copy_constructible_v<WebPreviewTransfer>);
static_assert(!std::is_move_constructible_v<WebPreviewTransfer>);
int main(){
    unsigned checks=0,failures=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failures;std::printf("FAIL %s\n",label);}};
    using A=WebAdmission;using H=WebHeaderCommit;using P=WebTransferPhase;
    constexpr auto yes=A::admitted;
    auto get=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"gzip"});
    auto head=plan_web_preview({yes,WebMethod::head,WebRoute::preview,true,"gzip"});
    auto no=plan_web_preview({yes,WebMethod::get,WebRoute::preview,true,"br"});
    auto const full=get.content_length();
    check(full>512,"fixture length");
    for(auto const& plan:{head,no}){
        WebPreviewTransfer s(plan,H::confirmed,yes);
        check(s.phase()==P::complete&&s.acknowledged()==0,"bodyless complete");
        check(s.offer(yes,512).bytes.empty()&&!s.acknowledge(yes,1,0),"no body");
        s.cancel();check(s.phase()==P::complete,"terminal complete stable");
    }
    for(auto h:{H::unconfirmed,static_cast<H>(255)}){
        WebPreviewTransfer s(get,h,yes);
        check(s.phase()==P::faulted&&s.offer(yes,1).bytes.empty(),"unconfirmed headers");
    }
    for(auto a:{A::denied,static_cast<A>(255)}){
        WebPreviewTransfer s(get,H::confirmed,a);
        check(s.phase()==P::cancelled&&s.offer(yes,1).bytes.empty(),"initial admission");
    }
    for(std::size_t request:{1U,7U,73U,511U,512U,513U}){
        WebPreviewTransfer s(get,H::confirmed,yes);
        std::uint32_t prev=0;
        while(s.acknowledged()<full){
            auto const offset=s.acknowledged();
            auto offer=s.offer(yes,request);
            check(offer.ticket>prev&&s.phase()==P::offered,"offer ticket");
            if(offer.bytes.empty()){check(false,"empty offer");break;}
            check(offer.bytes.data()==get.chunk(offset,request).data()&&offer.bytes.size()<=512,"borrowed exact range");
            auto written=offer.bytes.size()>1?offer.bytes.size()/2:1U;
            bool ok=s.acknowledge(yes,offer.ticket,written);
            check(ok&&s.acknowledged()==offset+written,"partial write");
            if(!ok)break;
            prev=offer.ticket;
        }
        check(s.phase()==P::complete&&s.acknowledged()==full,"full completion");
        check(s.offer(yes,1).bytes.empty()&&!s.acknowledge(yes,prev,1),"terminal no more bytes");
    }
    {
        WebPreviewTransfer s(get,H::confirmed,yes);
        check(s.offer(yes,0).bytes.empty()&&s.phase()==P::ready,"zero request");
        auto first=s.offer(yes,512);
        check(s.acknowledge(yes,first.ticket,0)&&s.acknowledged()==0&&s.phase()==P::ready,"backpressure");
        auto second=s.offer(yes,512);
        check(second.ticket!=first.ticket&&second.bytes.data()==first.bytes.data(),"retry same range fresh ticket");
        check(!s.acknowledge(yes,first.ticket,1)&&s.phase()==P::faulted&&s.acknowledged()==0,"stale ticket");
        check(s.offer(yes,512).bytes.empty(),"fault terminal");
    }
    {
        WebPreviewTransfer s(get,H::confirmed,yes);
        auto offer=s.offer(yes,512);
        check(!s.acknowledge(yes,offer.ticket,offer.bytes.size()+1)&&s.phase()==P::faulted,"overack");
        check(s.acknowledged()==0,"no overadvance");
    }
    {
        WebPreviewTransfer s(get,H::confirmed,yes);
        check(!s.acknowledge(yes,1,0)&&s.phase()==P::faulted,"unsolicited ack");
    }
    {
        WebPreviewTransfer s(get,H::confirmed,yes);
        auto first=s.offer(yes,512);
        check(!first.bytes.empty()&&s.offer(yes,1).bytes.empty()&&s.phase()==P::faulted,"overlapping offer");
    }
    for(auto revoked:{A::denied,static_cast<A>(255)}){
        WebPreviewTransfer s(get,H::confirmed,yes);
        auto first=s.offer(yes,512);
        check(s.acknowledge(yes,first.ticket,3),"prior write");
        auto second=s.offer(yes,512);
        check(!s.acknowledge(revoked,second.ticket,1)&&s.phase()==P::cancelled&&s.acknowledged()==3,"revoked before ack");
        check(s.offer(yes,512).bytes.empty(),"no resurrection");
        WebPreviewTransfer t(get,H::confirmed,yes);
        check(t.offer(revoked,512).bytes.empty()&&t.phase()==P::cancelled,"revoked before offer");
    }
    {
        WebPreviewTransfer s(get,H::confirmed,yes);
        auto first=s.offer(yes,std::numeric_limits<std::size_t>::max());
        check(first.bytes.size()==512,"maximum request bounded");
        s.cancel();s.cancel();
        check(s.phase()==P::cancelled&&!s.acknowledge(yes,first.ticket,1)&&s.acknowledged()==0,"explicit cancellation");
    }
    for(bool overrun:{false,true}){
        WebPreviewTransfer s(get,H::confirmed,yes);
        while(s.acknowledged()<full-1){
            auto first=s.offer(yes,full-1-s.acknowledged());
            if(first.bytes.empty()){check(false,"tail preparation");break;}
            bool ok=s.acknowledge(yes,first.ticket,first.bytes.size());
            if(!ok){check(false,"tail acknowledgement");break;}
        }
        check(s.acknowledged()==full-1&&s.phase()==P::ready,"one byte remains");
        auto last=s.offer(yes,512);
        check(last.bytes.size()==1,"last offer bounded");
        auto const written=overrun?2U:1U;
        bool ok=s.acknowledge(yes,last.ticket,written);
        check(ok==!overrun,"last write verdict");
        check(s.acknowledged()==(overrun?full-1:full),"last write exact offset");
        check(s.phase()==(overrun?P::faulted:P::complete),"last write terminal");
        check(s.offer(yes,1).bytes.empty(),"last write no resurrection");
    }
    std::printf("THERMION_WEB_TRANSFER_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
