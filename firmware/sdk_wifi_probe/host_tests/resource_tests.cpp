#include "sdk_resource_sample.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
namespace {
std::int64_t clocks[4]{};
multi_heap_info_t infos[2]{};
std::uint32_t masks[2]{};
unsigned calls{},checks{},failures{},heap_calls{},clock_calls{};
bool pair_mode{};
void reset(){
    calls=heap_calls=clock_calls=0;
    pair_mode=false;
    clocks[0]=100;clocks[1]=110;clocks[2]=111;clocks[3]=121;
    infos[0]={1000,2000,600,500,3,2,5};
    infos[1]={500,1000,300,200,2,1,3};
    masks[0]=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
    masks[1]=MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT;
}
void check(bool pass,char const* name){++checks;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
}
extern "C" std::int64_t esp_timer_get_time(){
    if((calls!=0&&calls!=2&&(!pair_mode||(calls!=3&&calls!=5)))||
       clock_calls>=(pair_mode?4U:2U))std::abort();
    ++calls;return clocks[clock_calls++];
}
extern "C" void heap_caps_get_info(multi_heap_info_t* out,std::uint32_t caps){
    if((calls!=1&&(!pair_mode||calls!=4))||!out||
       heap_calls>=(pair_mode?2U:1U)||caps!=masks[heap_calls])std::abort();
    ++calls;*out=infos[heap_calls++];
}
int main(){
    using namespace thm;
    using S=ResourceSampleStatus;
    for(unsigned scope=0;scope<2;++scope){
    for(unsigned mode=0;mode<12;++mode){
        reset();
        if(scope)masks[0]=masks[1];
        auto& first=clocks[0];auto& last=clocks[1];auto& info=infos[0];
        std::uint64_t budget=10;
        S expected=S::sampled;
        unsigned expected_calls=3;
        switch(mode){
        case 0:budget=0;expected=S::invalid_budget;expected_calls=0;break;
        case 1:first=-1;expected=S::invalid_clock;expected_calls=1;break;
        case 2:last=99;expected=S::invalid_clock;break;
        case 3:last=-1;expected=S::invalid_clock;break;
        case 4:last=111;expected=S::too_slow;break;
        case 5:info.largest_free_block=1001;expected=S::inconsistent;break;
        case 6:info.minimum_free_bytes=1001;expected=S::inconsistent;break;
        case 7:info={};break;
        case 8:last=first;break;
        case 9:first=0;last=std::numeric_limits<std::int64_t>::max();
            budget=static_cast<std::uint64_t>(last);break;
        case 10:info.total_free_bytes=std::numeric_limits<std::size_t>::max();
            info.largest_free_block=info.total_free_bytes;break;
        default:break;
        }
        auto const sample=scope?sample_internal_dma_heap(budget):sample_internal_heap(budget);
        check(sample.status==expected,"sample disposition");
        check(calls==expected_calls,"exact clock and heap call sequence");
        bool const timed=expected==S::sampled||expected==S::too_slow||expected==S::inconsistent;
        check(sample.began_us==(timed?static_cast<std::uint64_t>(first):0U)&&
              sample.ended_us==(timed?static_cast<std::uint64_t>(last):0U),"timestamp disposition");
        bool const valid=expected==S::sampled;
        check(sample.free_bytes==(valid?info.total_free_bytes:0U)&&
              sample.allocated_bytes==(valid?info.total_allocated_bytes:0U)&&
              sample.largest_free_block==(valid?info.largest_free_block:0U)&&
              sample.minimum_free_bytes==(valid?info.minimum_free_bytes:0U),"no metrics on rejected sample");
    }
    }
    using P=HeapPairStatus;
    for(unsigned mode=0;mode<18;++mode){
        reset();pair_mode=true;
        std::uint64_t budget=21;
        P expected=P::sampled;S detail=S::sampled;
        unsigned expected_calls=6,expected_heap=2;
        switch(mode){
        case 0:budget=0;expected=P::invalid_budget;detail=S::invalid_budget;expected_calls=0;expected_heap=0;break;
        case 1:clocks[0]=-1;expected=P::internal_failed;detail=S::invalid_clock;expected_calls=1;expected_heap=0;break;
        case 2:clocks[1]=99;expected=P::internal_failed;detail=S::invalid_clock;expected_calls=3;expected_heap=1;break;
        case 3:infos[0].largest_free_block=1001;expected=P::internal_failed;detail=S::inconsistent;expected_calls=3;expected_heap=1;break;
        case 4:budget=10;expected=P::too_slow;detail=S::too_slow;expected_calls=3;expected_heap=1;break;
        case 5:clocks[2]=-1;expected=P::dma_failed;detail=S::invalid_clock;expected_calls=4;expected_heap=1;break;
        case 6:clocks[3]=110;expected=P::dma_failed;detail=S::invalid_clock;break;
        case 7:clocks[3]=123;expected=P::too_slow;detail=S::too_slow;break;
        case 8:infos[1].minimum_free_bytes=501;expected=P::dma_failed;detail=S::inconsistent;break;
        case 9:clocks[2]=109;clocks[3]=110;expected=P::invalid_clock;detail=S::invalid_clock;expected_calls=4;expected_heap=1;break;
        case 10:clocks[2]=120;clocks[3]=122;expected=P::too_slow;detail=S::too_slow;break;
        case 11:infos[1].total_free_bytes=1500;break; // Sequential, not simultaneous.
        case 12:clocks[2]=110;clocks[3]=110;break;
        case 14:clocks[2]=121;expected=P::too_slow;detail=S::too_slow;expected_calls=4;expected_heap=1;break;
        case 15:clocks[2]=122;expected=P::too_slow;detail=S::too_slow;expected_calls=4;expected_heap=1;break;
        case 16:clocks[0]=0;clocks[1]=1;clocks[2]=std::numeric_limits<std::int64_t>::max()-1;
            clocks[3]=std::numeric_limits<std::int64_t>::max();budget=static_cast<std::uint64_t>(clocks[3]);break;
        case 17:clocks[2]=120;clocks[3]=121;break;
        default:break;
        }
        HeapPairSample pair{P::sampled,S::sampled,
                            {S::sampled,7,8,99,98,97,96},
                            {S::sampled,9,10,88,87,86,85}};
        check(sample_internal_heap_pair(pair,budget)==expected&&pair.status==expected&&pair.detail==detail,"pair disposition");
        check(calls==expected_calls&&heap_calls==expected_heap,"exact pair SDK calls and masks");
        bool const good=expected==P::sampled;
        check(pair.internal.free_bytes==(good?infos[0].total_free_bytes:0U)&&
              pair.dma.free_bytes==(good?infos[1].total_free_bytes:0U),"distinct pools; no sum or partial result");
        check(pair.internal.largest_free_block==(good?infos[0].largest_free_block:0U)&&
              pair.dma.largest_free_block==(good?infos[1].largest_free_block:0U)&&
              pair.internal.minimum_free_bytes==(good?infos[0].minimum_free_bytes:0U)&&
              pair.dma.minimum_free_bytes==(good?infos[1].minimum_free_bytes:0U),"separate largest and low water");
        check(pair.internal.allocated_bytes==(good?infos[0].total_allocated_bytes:0U)&&
              pair.dma.allocated_bytes==(good?infos[1].total_allocated_bytes:0U),"separate allocated bytes");
        check(pair.internal.status==(good?S::sampled:S::invalid_budget)&&
              pair.dma.status==(good?S::sampled:S::invalid_budget),"sampled states only on complete pair");
        check(pair.internal.began_us==(good?static_cast<std::uint64_t>(clocks[0]):0U)&&
              pair.internal.ended_us==(good?static_cast<std::uint64_t>(clocks[1]):0U)&&
              pair.dma.began_us==(good?static_cast<std::uint64_t>(clocks[2]):0U)&&
              pair.dma.ended_us==(good?static_cast<std::uint64_t>(clocks[3]):0U),"separate brackets");
    }
    for(unsigned mode=0;mode<8;++mode){
        reset();pair_mode=true;
        std::uint64_t anchor=90,budget=31;
        P expected=P::sampled;S detail=S::sampled;
        unsigned expected_calls=6,expected_heap=2;
        switch(mode){
        case 1:anchor=101;expected=P::invalid_clock;detail=S::invalid_clock;expected_calls=1;expected_heap=0;break;
        case 2:budget=10;expected=P::too_slow;detail=S::too_slow;expected_calls=1;expected_heap=0;break;
        case 3:budget=30;expected=P::too_slow;detail=S::too_slow;break;
        case 4:clocks[0]=-1;expected=P::invalid_clock;detail=S::invalid_clock;expected_calls=1;expected_heap=0;break;
        case 5:anchor=100;budget=21;break;
        case 6:budget=20;expected=P::too_slow;detail=S::too_slow;expected_calls=3;expected_heap=1;break;
        case 7:budget=0;expected=P::invalid_budget;detail=S::invalid_budget;expected_calls=0;expected_heap=0;break;
        default:break;
        }
        HeapPairSample pair{P::sampled,S::sampled,
                            {S::sampled,7,8,99,98,97,96},
                            {S::sampled,9,10,88,87,86,85}};
        check(sample_internal_heap_pair_since(pair,anchor,budget)==expected&&
              pair.status==expected&&pair.detail==detail,"anchored pair disposition");
        check(calls==expected_calls&&heap_calls==expected_heap,"anchored pair exact SDK queries");
        bool const good=expected==P::sampled;
        check(pair.internal.status==(good?S::sampled:S::invalid_budget)&&
              pair.dma.status==(good?S::sampled:S::invalid_budget)&&
              pair.internal.began_us==(good?100U:0U)&&pair.internal.ended_us==(good?110U:0U)&&
              pair.dma.began_us==(good?111U:0U)&&pair.dma.ended_us==(good?121U:0U),"anchored pair no partial brackets");
        check(pair.internal.free_bytes==(good?infos[0].total_free_bytes:0U)&&
              pair.dma.free_bytes==(good?infos[1].total_free_bytes:0U)&&
              pair.internal.allocated_bytes==(good?infos[0].total_allocated_bytes:0U)&&
              pair.dma.allocated_bytes==(good?infos[1].total_allocated_bytes:0U)&&
              pair.internal.minimum_free_bytes==(good?infos[0].minimum_free_bytes:0U)&&
              pair.dma.minimum_free_bytes==(good?infos[1].minimum_free_bytes:0U)&&
              pair.internal.largest_free_block==(good?infos[0].largest_free_block:0U)&&
              pair.dma.largest_free_block==(good?infos[1].largest_free_block:0U),"anchored pair no partial metrics");
    }
    std::printf("THERMION_SDK_RESOURCE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
