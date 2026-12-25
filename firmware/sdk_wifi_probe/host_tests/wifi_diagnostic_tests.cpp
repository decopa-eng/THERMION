#include "sdk_wifi_diagnostic_source.hpp"
#include "fake_sdk.hpp"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include <cstdio>
#include <cstdlib>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{},heap_calls{},task_calls{},clock_calls{},qualification_calls{};
std::int64_t tick{100};
bool qualified=true;
unsigned inject_stage{};
void check(bool pass,char const* name){++checks;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
bool qualify(void*) noexcept {++qualification_calls;return qualified;}
}
extern "C" std::int64_t esp_timer_get_time(){++clock_calls;return tick++;}
extern "C" void heap_caps_get_info(multi_heap_info_t* out,std::uint32_t caps){
    unsigned const index=heap_calls++%2U;
    if(!out||caps!=(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT|(index?MALLOC_CAP_DMA:0U)))std::abort();
    *out=index?multi_heap_info_t{50,100,40,30,2,1,3}:multi_heap_info_t{100,200,80,50,3,2,5};
    if(inject_stage==1&&index==1)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
    if(inject_stage==2&&index==1)qualified=false;
}
extern "C" UBaseType_t uxTaskGetSystemState(TaskStatus_t* out,UBaseType_t capacity,configRUN_TIME_COUNTER_TYPE* total){
    ++task_calls;
    if(!out||!total||capacity!=16||tick<0)std::abort();
    for(UBaseType_t i=0;i<capacity;++i)if(out[i].xTaskNumber||out[i].ulRunTimeCounter)std::abort();
    *total=static_cast<std::uint64_t>(tick-1);
    out[0]={1,eReady,*total/4};out[1]={2,eBlocked,*total/2};
    if(inject_stage==3)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
    return 2;
}
int main(int argc,char** argv){
    static_assert(!std::is_copy_constructible_v<SdkWifiDiagnosticSource>);
    static_assert(!std::is_move_constructible_v<SdkWifiDiagnosticSource>);
    if(argc!=2)return 2;
    char* end=nullptr;auto const mode=std::strtoul(argv[1],&end,10);
    if(!end||*end||mode>19)return 2;
    fake::reset();
    SdkWifiBootPreparation boot;
    SdkWifiPreparedSession wifi;
    SdkWifiDiagnosticSource source(boot,wifi,nullptr,mode==1?nullptr:qualify);
    SdkResourceCaptureSession diagnostic(7,source.port());
    ResourceCapture out{};
    constexpr ResourceCapturePolicy policy{30,200};
    using S=CaptureAttemptStatus;using P=ResourcePhase;
    auto capture_phase=[&](P phase,std::uint64_t epoch,std::uint64_t seq){
        auto const before=fake::state.count;
        check(diagnostic.capture(out,policy)==S::captured,"concrete diagnostic capture");
        check(out.before.phase==phase&&out.after.phase==phase&&out.before.epoch==epoch&&out.sequence==seq,"exact recorded phase");
        check(fake::state.count==before&&fake::state.lock_depth==0,"capture makes no lifecycle SDK calls");
    };
    auto reject_capture=[&]{
        auto const h=heap_calls,t=task_calls,c=clock_calls;
        auto const b=fake::state.count;
        out.sequence=99;out.task.count=16;
        check(diagnostic.capture(out,policy)==S::phase_invalid,"unqualified capture rejected");
        check(!out.sequence&&!out.task.count&&heap_calls==h&&task_calls==t&&clock_calls-c<=1U,"no heap/task sampling on invalid phase");
        check(fake::state.count==b&&fake::state.lock_depth==0,"no lifecycle calls on rejection");
    };
    if(mode==1||mode==2){
        if(mode==2)qualified=false;
        check(!source.record_boundary(),"missing qualification rejected");
        qualified=true;reject_capture();
    }else if(mode==3){
        reject_capture();check(!source.record_boundary(),"unrecorded source terminal");
    }else{
        check(source.record_boundary(),"explicit pre-init boundary");
        if(mode==4){
            check(!source.record_boundary(),"duplicate boundary rejected");reject_capture();
        }else if(mode==5||mode==13){
            tick=mode==5?-1:99;
            check(boot.prepare(true)==WifiBootResult::prepared&&wifi.bind(boot)==WifiSessionBinding::bound,"prepared before clock failure");
            check(!source.record_boundary(),"negative or regressed boundary clock rejected");reject_capture();
        }else{
            if(mode==0)capture_phase(P::pre_init,1,1);
            if(mode==6)fake::state.boot_fail_at=1;
            auto const prepared=boot.prepare(true)==WifiBootResult::prepared;
            check(prepared==(mode!=6),"boot setup");
            auto const bound=wifi.bind(boot)==WifiSessionBinding::bound;
            check(bound==prepared,"binding setup");
            if(mode==6){check(!source.record_boundary(),"failed boot cannot record");reject_capture();}
            else if(mode==7){reject_capture();check(!source.record_boundary(),"unrecorded advance terminal");}
            else if(mode==8){
                fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                check(!source.record_boundary(),"pending pre-start notice rejected");reject_capture();
                check(wifi.request_start(static_cast<std::uint64_t>(tick++),1000,true,true,true)==WifiStartPhase::failed,"contradiction remains latched");
            }else if(mode==14){
                check(wifi.request_start(static_cast<std::uint64_t>(tick++),1000,true,true,true)==WifiStartPhase::checked_mode,"skip preparation setup");
                check(wifi.poll_start(static_cast<std::uint64_t>(tick++))==WifiStartPhase::checking_return,"explicit start setup");
                fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                check(wifi.poll_start(static_cast<std::uint64_t>(tick++))==WifiStartPhase::start_observed,"raw start setup");
                check(!source.record_boundary(),"skipped prepared boundary rejected");reject_capture();
            }else{
                check(source.record_boundary(),"explicit bound preparation");
                if(mode==0)capture_phase(P::prepared,2,2);
                if(mode==9){
                    qualified=false;reject_capture();qualified=true;
                    check(!source.record_boundary(),"lost qualification cannot revive");
                }else if(mode==10){
                    source.lose();reject_capture();
                }else{
                    check(wifi.request_start(static_cast<std::uint64_t>(tick++),1000,true,true,true)==WifiStartPhase::checked_mode,"owner start request");
                    if(mode==11){
                        check(!source.record_boundary(),"intermediate state not a boundary");reject_capture();
                        check(fake::count(fake::Call::start)==0,"diagnostic never drives start");
                    }else{
                        check(wifi.poll_start(static_cast<std::uint64_t>(tick++))==WifiStartPhase::checking_return,"explicit owner SDK start");
                        fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                        check(wifi.poll_start(static_cast<std::uint64_t>(tick++))==WifiStartPhase::start_observed,"actual local start observation");
                        if(mode==15){
                            --tick;--tick;
                            check(!source.record_boundary(),"record clock earlier than owner poll rejected");
                            reject_capture();
                            check(wifi.take().status==RawWifiRead::empty,"clock mismatch does not mutate start owner");
                        }else{
                        check(source.record_boundary(),"explicit raw start boundary");
                        if(mode==16){
                            auto const future=static_cast<std::uint64_t>(tick+100);
                            check(wifi.poll_start(future)==WifiStartPhase::start_observed,"later owner clock");
                            reject_capture();
                            check(wifi.take().status==RawWifiRead::empty,"reconcile clock mismatch leaves owner intact");
                        }else if(mode>=17){
                            inject_stage=static_cast<unsigned>(mode-16);
                            auto const h=heap_calls,t=task_calls;
                            check(diagnostic.capture(out,policy)==S::phase_invalid,"loss during sampling rejects capture");
                            check(!out.sequence&&!out.task.count&&!out.heap.internal.free_bytes,"no partial sample");
                            check(heap_calls==h+2&&task_calls==t+(mode==19?1U:0U),"no subsequent task query after middle loss");
                            inject_stage=0;qualified=true;
                            reject_capture();
                            if(mode!=18)check(wifi.take().status==RawWifiRead::lost,"local contradiction latched");
                        }else{
                        capture_phase(P::started,3,mode==0?3U:1U);
                        if(mode==12){
                            ResourcePhaseTracker other(7);
                            auto port=source.port();
                            check(!port.reconcile(port.context,other),"no second tracker");
                            reject_capture();
                        }else{
                            fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                            reject_capture();
                            check(wifi.take().status==RawWifiRead::lost,"unexpected late event latched");
                        }
                        }
                        }
                    }
                }
            }
        }
    }
    check(fake::count(fake::Call::start)<2&&fake::count(fake::Call::stop)==0&&
          fake::count(fake::Call::tcpip_exec)==0,"no diagnostic start stop or netif command");
    fake::reset();
    std::printf("THERMION_SDK_WIFI_DIAGNOSTIC_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
