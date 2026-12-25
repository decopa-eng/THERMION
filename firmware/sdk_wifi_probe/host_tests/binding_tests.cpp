#include "fake_sdk.hpp"
#include "sdk_wifi_prepared_session.hpp"
#include <cstdio>
#include <cstdlib>
#include <type_traits>
using namespace thm;
using B=WifiSessionBinding;
using TP=WifiTeardownPhase;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* msg){++checks;if(!ok){++failures;std::printf("FAIL %s\n",msg);}}
}
int main(int argc,char** argv){
    static_assert(!std::is_move_constructible_v<SdkWifiPreparedSession>);
    if(argc!=2)return 2;
    char* end=nullptr;auto const scenario=std::strtoul(argv[1],&end,10);
    if(!end||*end||scenario>43)return 2;
    fake::reset();
    SdkWifiBootPreparation boot;
    SdkWifiPreparedSession session,other,early,cancelled;
    check(session.take().status==RawWifiRead::lost&&session.poll(0)==TP::failed,"no unbound observation");
    check(early.bind(boot)==B::unavailable&&fake::state.adds==0,"fresh boot cannot bind");
    cancelled.cancel();
    check(cancelled.binding()==B::unavailable,"cancel before bind");
    if(scenario>=1&&scenario<=8)fake::state.boot_fail_at=static_cast<unsigned>(scenario);
    if(scenario==9)fake::state.add_fail_at=1;
    if(scenario==10||scenario==11)fake::state.add_fail_at=2;
    if(scenario==11)fake::state.remove_fail_at=1;
    auto const prepared=boot.prepare(true)==WifiBootResult::prepared;
    check(prepared==(scenario==0||scenario>=9),"boot disposition");
    check(early.bind(boot)==B::unavailable&&cancelled.bind(boot)==B::unavailable&&fake::state.adds==0,"terminal rejected binding cannot consume");
    auto const result=session.bind(boot);
    auto const expected=scenario==0||scenario>=12?B::bound:scenario<=8?B::unavailable:B::quarantined;
    check(result==expected&&!boot.available(),"exact one-shot consumption");
    auto const adds=fake::state.adds;
    check(adds==(scenario==0||scenario>=10?2U:scenario==9?1U:0U),"exact handler acquisitions");
    check(other.bind(boot)==B::unavailable&&session.bind(boot)==expected&&fake::state.adds==adds,"no duplicate registration");
    check(boot.prepare(true)==boot.result()&&!boot.available(),"no boot rearm");
    if(result==B::bound){
        if(scenario==0){
        ip_event_got_ip_t ip{&fake::state.boot_netif,{{1},{2},{3}},true};
        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
        auto const raw=session.take();
        check(raw.status==RawWifiRead::lost,"unstarted raw notice not exposed");
        check(session.begin(1,0,20,true,true)==TP::checking_handlers&&session.poll(1)==TP::stopping,"bound teardown");
        fake::state.up=false;fake::state.dhcp=ESP_NETIF_DHCP_INIT;
        check(session.poll(2)==TP::awaiting_producers,"down witness");
        check(session.confirm_producers({1,3,true,true},3)==TP::draining&&fake::dispatch_one(),"external receipt and marker");
        check(session.poll(4)==TP::checking_close&&session.poll(5)==TP::sequence_complete,"historical completion");
        check(session.take().status==RawWifiRead::lost&&other.bind(boot)==B::unavailable,"no rebind after completion");
        }else if(scenario>=38){
            using S=WifiStartPhase;
            using N=WifiNetifMembership;
            check(session.observe_netif(0)==N::unavailable&&fake::count(fake::Call::tcpip_exec)==0,"unstarted query cannot activate");
            check(session.request_start(2,10,true,true,true)==S::checked_mode,"membership setup");
            check(session.observe_netif(2)==N::unavailable&&fake::count(fake::Call::start)==0,"query never starts STA");
            check(session.poll_start(3)==S::checking_return,"membership start request");
            fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
            check(session.poll_start(4)==S::start_observed,"membership raw start observed");
            fake::state.membership_expected=&fake::state.boot_netif;
            fake::state.membership_mode=scenario==38||scenario==42||scenario==43?1U:scenario==40?2U:0U;
            if(scenario==41)fake::state.tcpip_ok=false;
            if(scenario==42)fake::state.tcpip_notice_after=true;
            auto const v=session.observe_netif(scenario==43?3U:5U);
            auto const expected_v=scenario==38?N::listed:scenario==39||scenario==40?N::absent:N::unavailable;
            check(v==expected_v,"bound membership exact result");
            check(fake::count(fake::Call::tcpip_exec)==(scenario==43?0U:1U),"clock regression blocks query");
            check(session.poll_start(6)==(scenario==38?S::start_observed:S::failed),"membership never grants link readiness");
            check(session.take().status==(scenario==38?RawWifiRead::empty:RawWifiRead::lost),"no positive link publication");
            check(fake::count(fake::Call::start)==1,"no second radio start");
        }else if(scenario>=28){
            using S=WifiStartPhase;
            auto const starts=[&]{return fake::count(fake::Call::start);};
            if(scenario==28)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
            auto p=session.request_start(2,10,true,true,true);
            check(p==(scenario==28?S::failed:S::checked_mode),"start observation initial gate");
            if(scenario==29)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
            if(scenario==30||scenario==35)fake::state.start_emit_notice=true;
            if(scenario==35)fake::state.start_ok=false;
            p=session.poll_start(3);
            bool const blocked=scenario==28||scenario==29;
            check(starts()==(blocked?0U:1U),"start observation exact call count");
            check(p==(blocked||scenario==35?S::failed:S::checking_return),"start request result");
            if(p==S::checking_return){
                if(scenario==31||scenario==32||scenario==33||scenario==36||scenario==37)
                    fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                if(scenario==32)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                if(scenario==33){
                    ip_event_got_ip_t ip{&fake::state.boot_netif,{{1},{2},{3}},true};
                    fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
                }
                p=session.poll_start(scenario==36?10U:4U);
                auto expected_phase=scenario==32||scenario==33||scenario==36?S::failed:
                    scenario==34?S::start_returned:S::start_observed;
                check(p==expected_phase,"exact start notice and deadline");
                if(p==S::start_returned){
                    check(session.take().status==RawWifiRead::lost,"return alone not observed");
                    check(session.poll_start(9)==S::start_returned&&session.poll_start(10)==S::failed,"missing notice expires");
                }else if(p==S::start_observed){
                    check(session.take().status==RawWifiRead::empty,"start notice not link publication");
                    if(scenario==37)check(session.poll_start(3)==S::failed,"regressed clock after observation");
                    else{
                        fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                        check(session.poll_start(5)==S::failed,"duplicate after observation");
                    }
                }
            }
            fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
            check(session.poll_start(11)==S::failed&&session.take().status==RawWifiRead::lost,"late start never revives");
            check(session.request_start(11,20,true,true,true)==S::failed&&starts()==(blocked?0U:1U),"never retry start");
        }else{
            using S=WifiStartPhase;
            auto const mode_count=[&]{return fake::count(fake::Call::mode);};
            auto const start_count=[&]{return fake::count(fake::Call::start);};
            ip_event_got_ip_t ip{&fake::state.boot_netif,{{1},{2},{3}},true};
            bool exclusive=true,quiet=true,accounted=true;
            if(scenario==13)exclusive=false;
            if(scenario==14)quiet=false;
            if(scenario==15)accounted=false;
            if(scenario==16)fake::state.mode=WIFI_MODE_APSTA;
            if(scenario==17)fake::state.mode_ok=false;
            if(scenario==18)fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
            auto p=session.request_start(2,scenario==19?2U:10U,exclusive,quiet,accounted);
            bool const rejected=scenario>=13&&scenario<=19;
            check(p==(rejected?S::failed:S::checked_mode),"initial activation exact gate");
            check(start_count()==0&&mode_count()==((scenario>=13&&scenario<=15)||scenario==18||scenario==19?0U:1U),"no early start");
            check(session.request_start(2,10,true,true,true)==p&&start_count()==0,"no request replay");
            if(rejected){
                check(session.poll_start(3)==S::failed&&session.take().status==RawWifiRead::lost,"rejected start terminal");
            }else{
                if(scenario==20)fake::state.start_ok=false;
                if(scenario==21)fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
                if(scenario==22)fake::state.start_emit_ip=true;
                if(scenario==23)session.cancel();
                if(scenario==24)check(session.begin(1,2,10,true,true)==TP::checking_handlers,"teardown before start");
                p=session.poll_start(scenario==25?1U:scenario==26?10U:3U);
                bool const blocked=scenario==21||scenario==23||scenario==24||scenario==25||scenario==26;
                check(start_count()==(blocked?0U:1U),"single SDK start call or none");
                check(p==(blocked||scenario==20?S::failed:S::checking_return),"exact SDK return disposition");
                if(p==S::checking_return){
                    p=session.poll_start(scenario==27?10U:4U);
                    check(p==(scenario==22||scenario==27?S::failed:S::start_returned),"post-call clock and unexpected notice");
                    if(p==S::start_returned){
                        check(session.take().status==RawWifiRead::lost,"SDK return alone not observed");
                        fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_START);
                        check(session.poll_start(5)==S::start_observed&&session.take().status==RawWifiRead::empty,"start observed is not connection");
                        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
                        check(session.take().status==RawWifiRead::lost&&session.poll_start(5)==S::failed,"unexpected post-start IP fails closed");
                    }
                }
                check(session.poll_start(5)==S::failed&&session.request_start(5,10,true,true,true)==S::failed,"activation never rearmed");
                check(start_count()==(blocked?0U:1U),"no start retry");
            }
            // An ambiguous start still needs a separate explicit stop request.
            if(scenario!=23&&scenario!=24){
                check(session.begin(1,5,20,true,true)==TP::checking_handlers,"retained resources support explicit teardown");
                bool const stop_forbidden=scenario==16||scenario==17;
                check(session.poll(6)==(stop_forbidden?TP::failed:TP::stopping),"explicit stop respects STA mode guard");
                check(fake::count(fake::Call::stop)==(stop_forbidden?0U:1U),"no SDK stop in APSTA or unknown mode");
            }
        }
    }else{
        check(session.take().status==RawWifiRead::lost&&session.begin(1,0,20,true,true)==TP::failed&&
            session.confirm_producers({1,0,true,true},0)==TP::failed&&fake::count(fake::Call::stop)==0,"failed binding inert");
        int data=0;fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&data);
        check(session.take().status==RawWifiRead::lost,"retained callbacks cannot publish");
    }
    session.cancel();
    check(fake::state.lock_depth==0,"balanced locks");
    fake::reset(); // End synthetic loop lifetime before destroying any quarantined context.
    std::printf("THERMION_SDK_BINDING_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
