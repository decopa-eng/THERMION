#include "fake_sdk.hpp"
#include "sdk_wifi_teardown.hpp"
#include "sdk_wifi_health.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm;
using fake::Call;
using TP=WifiTeardownPhase;
using RP=WifiRegistrationPhase;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* msg){++checks;if(!ok){++failures;std::printf("FAIL %s\n",msg);}}
bool start(SdkWifiTeardown& x){
    return x.attach()==RP::attached&&x.begin(1,0,20,true,true)==TP::checking_handlers&&x.poll(1)==TP::stopping;
}
bool down(SdkWifiTeardown& x){
    fake::state.up=false;fake::state.dhcp=ESP_NETIF_DHCP_INIT;
    return x.poll(2)==TP::awaiting_producers;
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<SdkWifiTeardown>);
    esp_netif_t netif{1},other{2};
    int payload=0;
    constexpr WifiIpv4Tuple tuple{1,2,3};
    ip_event_got_ip_t ip{&netif,{{1},{2},{3}},true};
    fake::reset();
    {
        SdkWifiTeardown x(&netif);
        check(x.take().status==RawWifiRead::lost,"before attach");
        check(x.attach()==RP::attached&&x.attach()==RP::attached&&fake::state.adds==2,"exact attach");
        fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&payload);
        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
        ip.ip_info.ip.addr=99;
        auto sample=x.take();check(sample.status==RawWifiRead::notice&&sample.notice.kind==RawWifiKind::association,"association mapped");
        sample=x.take();check(sample.status==RawWifiRead::notice&&sample.notice==RawWifiNotice{RawWifiKind::ipv4,1,2,3,true},"IP copied not borrowed");
        check(x.take().status==RawWifiRead::empty,"queue empty");
        check(x.begin(1,0,20,true,true)==TP::checking_handlers&&fake::count(Call::stop)==0,"close before stop");
        check(fake::state.calls[2]==Call::remove_ip&&fake::state.calls[3]==Call::remove_wifi,"reverse SDK removal");
        check(x.take().status==RawWifiRead::lost&&x.attach()==RP::closed,"closed cannot reattach");
        check(x.poll(1)==TP::stopping&&fake::count(Call::stop)==1,"stop once");
        check(x.poll(2)==TP::stopping,"netif still up");
        fake::state.up=false;check(x.poll(3)==TP::stopping,"DHCP running");
        fake::state.dhcp=ESP_NETIF_DHCP_INIT;
        check(x.poll(4)==TP::awaiting_producers&&fake::count(Call::post)==0,"down is not drain");
        check(x.confirm_producers({1,5,true,true},5)==TP::draining,"exact producer receipt");
        auto id=fake::state.posted_id;fake::deliver_marker(id-1);
        check(x.poll(6)==TP::draining,"wrong marker");
        check(fake::dispatch_one(),"posted marker dispatched from FIFO");check(x.poll(7)==TP::checking_close&&fake::count(Call::remove_marker)==1,"marker removed");
        check(x.poll(8)==TP::sequence_complete,"post-close clock check");
        x.cancel();check(x.poll(20)==TP::sequence_complete&&fake::count(Call::stop)==1,"terminal");
    }
    ip.ip_info.ip.addr=1;
    for(unsigned mode=0;mode<9;++mode){
        fake::reset();SdkWifiTeardown x(&netif);check(x.attach()==RP::attached,"callback setup");
        switch(mode){
        case 0:fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED);break;
        case 1:fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP);break;
        case 2:{auto wrong=ip;wrong.esp_netif=&other;fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&wrong);break;}
        case 3:{auto zero=ip;zero.ip_info.ip.addr=0;fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&zero);break;}
        case 4:fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_STOP);break;
        case 5:fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED);break;
        case 6:fake::deliver(IP_EVENT,IP_EVENT_STA_LOST_IP);break;
        case 7:fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_AUTHMODE_CHANGE);break;
        default:for(unsigned i=0;i<5;++i)fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&payload);break;
        }
        check(x.take().status==RawWifiRead::lost,"callback loss mapping");
        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
        check(x.take().status==RawWifiRead::lost,"late positive never revives");x.cancel();
    }
    for(unsigned fail=1;fail<=2;++fail){
        fake::reset();fake::state.add_fail_at=fail;SdkWifiTeardown x(&netif);
        check(x.attach()==RP::closed&&fake::state.adds==fail&&fake::state.removes==fail-1,"registration rollback");
        check(x.begin(1,0,20,true,true)==TP::failed&&fake::count(Call::stop)==0,"failed registration no stop");
    }
    for(unsigned fail=1;fail<=2;++fail){
        fake::reset();SdkWifiTeardown x(&netif);check(x.attach()==RP::attached,"remove setup");
        fake::state.remove_fail_at=fail;
        check(x.begin(1,0,20,true,true)==TP::failed&&fake::state.removes==2,"remove failure quarantines");
        check(x.attach()==RP::quarantined&&x.poll(1)==TP::failed&&fake::count(Call::stop)==0,"quarantine no restart");
        fake::deliver(WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&payload);
        fake::deliver(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip);
        check(x.take().status==RawWifiRead::lost,"retained callback context inert");
        fake::reset(); // Explicit end of fake loop lifetime before context destruction.
    }
    for(unsigned mode=0;mode<4;++mode){
        fake::reset();SdkWifiTeardown x(&netif);check(x.attach()==RP::attached,"stop setup");
        if(mode==0)fake::state.mode=WIFI_MODE_APSTA;
        if(mode==1)fake::state.mode_ok=false;
        if(mode==2)fake::state.stop_ok=false;
        check(x.begin(1,0,20,true,true)==TP::checking_handlers,"stop gates setup");
        auto const phase=x.poll(mode==3?20U:1U);
        check(phase==TP::failed&&fake::count(Call::stop)==(mode==2?1U:0U),"stop failure or deadline");
    }
    std::int32_t prior_id=0;
    for(unsigned mode=0;mode<6;++mode){
        fake::reset();SdkWifiTeardown x(&netif);
        check(start(x)&&down(x),"marker setup");fake::state.immediate=true;
        if(mode==0)fake::state.add_fail_at=3;
        if(mode==1)fake::state.post_ok=false;
        if(mode==2)fake::state.remove_fail_at=3;
        auto phase=x.confirm_producers({1,3,true,true},3);
        if(fake::state.posted_id){check(fake::state.posted_id>prior_id,"boot-lifetime marker ID");prior_id=fake::state.posted_id;}
        if(mode<=1)check(phase==TP::failed&&fake::count(Call::remove_marker)==(mode==1?1U:0U),"failed add/post cleanup");
        else {
            check(phase==TP::draining,"immediate callback still requires poll");
            if(mode==3){x.cancel();check(x.poll(4)==TP::failed,"cancel marker");}
            else if(mode==4)check(x.poll(20)==TP::failed,"marker timeout");
            else {
                phase=x.poll(4);check(phase==(mode==2?TP::failed:TP::checking_close),"marker close result");
                check(x.poll(5)==(mode==2?TP::failed:TP::sequence_complete),"final disposition");
            }
            check(fake::count(Call::remove_marker)==1,"exact marker removal");
        }
        x.cancel();check(fake::state.lock_depth==0,"balanced critical sections");
        fake::reset(); // Fake-only disposal of quarantined registrations.
    }
    for(unsigned mode=0;mode<7;++mode){
        fake::reset();
        if(mode==0)fake::state.aid=0;
        if(mode==1)fake::state.aid_ok=false;
        if(mode==2)fake::state.up=false;
        if(mode==3)fake::state.ip_ok=false;
        if(mode==4)fake::state.flip_up_after_ip=true;
        if(mode==5)fake::state.info.gw.addr=9;
        check(sdk_wifi_health(&netif,tuple)==(mode==6?WifiHealthVerdict::no_contradiction:WifiHealthVerdict::revoke),"SDK negative health mapping");
        check(fake::count(Call::ip)==(mode>=3?1U:0U),"health short circuit");
    }
    fake::reset();check(sdk_wifi_health(nullptr,tuple)==WifiHealthVerdict::revoke&&fake::state.count==0,"null netif");
    {SdkWifiTeardown x(nullptr);check(x.attach()==RP::closed&&fake::state.adds==0,"null registration");}
    fake::reset();
    {
        // Documented limitation: an old queued event is delivered using
        // the registry at dispatch, not the registry when it was posted.
        check(fake::enqueue(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip),"old IP queued before registration");
        SdkWifiTeardown x(&netif);
        check(x.attach()==RP::attached&&fake::dispatch_one(),"old event delivered to new raw collector");
        auto sample=x.take();
        check(sample.status==RawWifiRead::notice&&sample.notice.kind==RawWifiKind::ipv4,
            "raw observation does not establish origin");
        x.cancel();
    }
    fake::reset();
    {
        SdkWifiTeardown x(&netif);
        check(x.attach()==RP::attached,"FIFO setup");
        check(fake::enqueue(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip),"old event queued");
        check(x.begin(1,0,20,true,true)==TP::checking_handlers&&x.poll(1)==TP::stopping&&down(x),"close then down");
        check(x.confirm_producers({1,3,true,true},3)==TP::draining&&fake::state.queue_count==2,"marker behind old record");
        check(fake::dispatch_one()&&x.take().status==RawWifiRead::lost&&x.poll(4)==TP::draining,"old record drained first without publication");
        check(fake::dispatch_one()&&x.poll(5)==TP::checking_close&&x.poll(6)==TP::sequence_complete,"FIFO marker completes after older record");
        check(!fake::dispatch_one(),"FIFO empty");
    }
    fake::reset();
    {
        SdkWifiTeardown x(&netif);
        check(start(x)&&down(x),"queue full setup");
        for(unsigned i=0;i<4;++i)check(fake::enqueue(IP_EVENT,IP_EVENT_STA_GOT_IP,&ip),"fill SDK queue");
        check(!fake::enqueue(IP_EVENT,IP_EVENT_STA_LOST_IP),"upstream event loss observable in double");
        check(x.confirm_producers({1,3,true,true},3)==TP::failed&&fake::count(Call::remove_marker)==1,"marker post full queue fails and removes handler");
        for(unsigned i=0;i<4;++i)check(fake::dispatch_one(),"drain old event after failure");
        check(x.poll(4)==TP::failed&&x.take().status==RawWifiRead::lost,"late drain cannot revive");
    }
    fake::reset();
    {
        SdkWifiTeardown x(&netif);
        check(start(x)&&down(x),"unaccounted loss setup");
        check(x.confirm_producers({1,3,true,false},3)==TP::failed&&fake::count(Call::post)==0,
            "unaccounted upstream loss blocks marker");
    }
    fake::reset();
    {
        SdkWifiDrainProbe old_marker,new_marker;
        check(old_marker.begin(0,20,true,true)==WifiFencePhase::pending,"old marker queued");
        check(old_marker.close(),"old marker handler removed");
        check(new_marker.begin(0,20,true,true)==WifiFencePhase::pending&&fake::state.queue_count==2,"new marker queued");
        check(fake::dispatch_one()&&new_marker.poll(1)==WifiFencePhase::pending,"old queued marker cannot match new ID");
        check(fake::dispatch_one()&&new_marker.poll(2)==WifiFencePhase::observed,"new marker matches");
        check(new_marker.close()&&!fake::dispatch_one(),"new marker cleanup");
    }
    for(unsigned mode=0;mode<7;++mode){
        fake::reset();
        fake::state.membership_expected=&netif;
        fake::state.membership_mode=mode==1?1U:mode==2?2U:0U;
        if(mode==3)fake::state.impl_ok=false;
        if(mode==4)fake::state.tcpip_ok=false;
        if(mode==5)fake::state.tcpip_skip=true;
        if(mode==6)fake::state.impl.num=255;
        auto const verdict=sdk_wifi_netif_membership(&netif);
        auto const expected=mode==1?WifiNetifMembership::listed:
            mode==4||mode==5?WifiNetifMembership::unavailable:WifiNetifMembership::absent;
        check(verdict==expected,"exact list membership diagnostic");
        check(fake::count(Call::tcpip_exec)==1&&!fake::state.tcpip_context,"synchronous TCPIP context");
        check(fake::count(Call::netif_impl)==(mode==4||mode==5?0U:1U),"no impl lookup outside callback");
        check(fake::count(Call::netif_lookup)==(mode<=2?1U:0U),"only valid nonzero index searched");
    }
    fake::reset();
    check(sdk_wifi_netif_membership(nullptr)==WifiNetifMembership::unavailable&&fake::state.count==0,"null membership no SDK");
    std::printf("THERMION_SDK_ADAPTER_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
