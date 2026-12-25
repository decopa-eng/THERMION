#include "sdk_resource_sample.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
namespace {
std::int64_t first{},last{};
multi_heap_info_t info{};
unsigned calls{},checks{},failures{};
void check(bool pass,char const* name){++checks;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
}
extern "C" std::int64_t esp_timer_get_time(){
    if(calls==0){++calls;return first;}
    if(calls==2){++calls;return last;}
    std::abort();
}
extern "C" void heap_caps_get_info(multi_heap_info_t* out,std::uint32_t caps){
    if(calls!=1||!out||caps!=(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))std::abort();
    ++calls;*out=info;
}
int main(){
    using namespace thm;
    using S=ResourceSampleStatus;
    for(unsigned mode=0;mode<12;++mode){
        calls=0;first=100;last=110;info={1000,2000,600,500,3,2,5};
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
        auto const sample=sample_internal_heap(budget);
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
    std::printf("THERMION_SDK_RESOURCE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
