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
    if(!end||*end||scenario>11)return 2;
    fake::reset();
    SdkWifiBootPreparation boot;
    SdkWifiPreparedSession session,other,early,cancelled;
    check(session.take().status==RawWifiRead::lost&&session.poll(0)==TP::failed,"no unbound observation");
    check(early.bind(boot)==B::unavailable&&fake::state.adds==0,"fresh boot cannot bind");
    cancelled.cancel();
    check(cancelled.binding()==B::unavailable,"cancel before bind");
    if(scenario>=1&&scenario<=8)fake::state.boot_fail_at=static_cast<unsigned>(scenario);
    if(scenario==9)fake::state.add_fail_at=1;
    if(scenario>=10)fake::state.add_fail_at=2;
    if(scenario==11)fake::state.remove_fail_at=1;
    auto const prepared=boot.prepare(true)==WifiBootResult::prepared;
    check(prepared==(scenario==0||scenario>=9),"boot disposition");
    check(early.bind(boot)==B::unavailable&&cancelled.bind(boot)==B::unavailable&&fake::state.adds==0,"terminal rejected binding cannot consume");
    auto const result=session.bind(boot);
    auto const expected=scenario==0?B::bound:scenario<=8?B::unavailable:B::quarantined;
    check(result==expected&&!boot.available(),"exact one-shot consumption");
    auto const adds=fake::state.adds;
    check(adds==(scenario==0||scenario>=10?2U:scenario==9?1U:0U),"exact handler acquisitions");
    check(other.bind(boot)==B::unavailable&&session.bind(boot)==expected&&fake::state.adds==adds,"no duplicate registration");
    check(boot.prepare(true)==boot.result()&&!boot.available(),"no boot rearm");
    if(result==B::bound){
        ip_event_got_ip_t ip{&fake::state.boot_netif,{{1},{2},{3}},true};
        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
        auto const raw=session.take();
        check(raw.status==RawWifiRead::notice&&raw.notice.kind==RawWifiKind::ipv4,"bound exact netif");
        check(session.begin(1,0,20,true,true)==TP::checking_handlers&&session.poll(1)==TP::stopping,"bound teardown");
        fake::state.up=false;fake::state.dhcp=ESP_NETIF_DHCP_INIT;
        check(session.poll(2)==TP::awaiting_producers,"down witness");
        check(session.confirm_producers({1,3,true,true},3)==TP::draining&&fake::dispatch_one(),"external receipt and marker");
        check(session.poll(4)==TP::checking_close&&session.poll(5)==TP::sequence_complete,"historical completion");
        check(session.take().status==RawWifiRead::lost&&other.bind(boot)==B::unavailable,"no rebind after completion");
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
