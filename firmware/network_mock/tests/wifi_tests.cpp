#include "thm/mock_wifi.hpp"
#include "thm/mock_wifi_ingress.hpp"
#include "thm/wifi_raw_inbox.hpp"
#include "thm/wifi_registration.hpp"
#include "thm/wifi_drain_fence.hpp"
#include "thm/wifi_marker_ids.hpp"
#include "thm/wifi_health.hpp"
#include "thm/mock_wifi_supervision.hpp"
#include "thm/wifi_stop_witness.hpp"
#include "thm/wifi_teardown.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool v,char const* s) {++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",s);}}
constexpr LinkPolicy policy{10,2,3,3};
constexpr auto ok=LinkResult::accepted, retired=LinkResult::retired, ignored=LinkResult::ignored;
constexpr auto assoc=LinkEventKind::associated, ip=LinkEventKind::ip_ready;
bool ready(MockWifi& w,Tick t,std::uint64_t a) {
    return w.event({a,1,assoc},t)==ok&&w.event({a,2,ip},t)==ok;
}
void unavailable(MockWifi const& w) {
    auto v=w.view();check(!v.ip&&!v.link_token,"no link token");check(!v.association,"no association");
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<MockWifi>);
    MockWifi w(policy);
    unavailable(w);
    check(w.start(0)==ok,"start");
    check(w.view().cleanup_required&&w.view().deadline==10,"owned bounded attempt");
    check(w.start(0)==LinkResult::rejected,"no duplicate start");
    check(w.event({1,1,assoc},1)==ok,"association");
    check(w.view().association&&!w.view().ip&&!w.view().link_token,"association not IP");
    check(w.event({1,2,ip},2)==ok,"IP");
    check(w.view().link_token==1&&!w.view().deadline,"link token only");
    check(w.event({1,2,ip},2)==ignored,"duplicate not renewal");
    check(w.event({1,3,LinkEventKind::ip_changed},3)==retired,"IP change retires");
    unavailable(w);
    check(w.view().cleanup_required&&w.view().phase==LinkPhase::retiring,"wait for cleanup");
    check(w.poll(100)==ignored,"no retry before cleanup");
    check(w.cleanup_complete(2,100)==ignored,"wrong cleanup identity");
    check(w.event({1,4,assoc},100)==ignored,"retired callback");
    check(w.cleanup_complete(1,100)==ok,"exact cleanup");
    check(w.view().phase==LinkPhase::backoff&&w.view().deadline==102&&!w.view().cleanup_required,"bounded retry");
    check(w.cleanup_complete(1,101)==ignored,"duplicate cleanup");
    check(w.poll(101)==ignored,"not early");
    check(w.poll(102)==ok&&w.view().attempt==2,"new attempt");
    check(w.event({1,5,ip},102)==ignored,"old callback cannot affect new attempt");
    check(ready(w,103,2)&&w.view().link_token==2,"new token");
    w.notify_loss();unavailable(w);
    check(w.cleanup_complete(2,104)==ok&&w.view().deadline==107,"capped exponential delay");
    check(w.poll(107)==ok,"third attempt");
    check(w.poll(117)==retired,"inclusive deadline");
    check(w.cleanup_complete(3,117)==ok&&w.view().phase==LinkPhase::stopped,"retry budget exhausted");
    check(w.poll(200)==ignored&&w.start(200)==LinkResult::rejected,"no automatic restart");
    MockWifi conflict(policy);check(conflict.start(0)==ok&&ready(conflict,1,1),"duplicate conflict setup");
    check(conflict.event({1,2,LinkEventKind::disconnected},1)==retired,"same sequence different event retires");
    unavailable(conflict);
    check(conflict.view().cleanup_required,"conflict retains ownership");
    MockWifi gap(policy);check(gap.start(0)==ok,"gap start");
    check(gap.event({1,2,assoc},0)==retired,"gap retires");unavailable(gap);
    MockWifi zero(policy);check(zero.start(0)==ok,"zero start");
    check(zero.event({1,0,assoc},0)==retired,"zero sequence rejected");
    MockWifi ordering(policy);check(ordering.start(0)==ok,"order start");
    check(ordering.event({1,1,ip},0)==retired,"IP before association");
    MockWifi malformed(policy);check(malformed.start(0)==ok,"malformed start");
    check(malformed.event({1,1,static_cast<LinkEventKind>(255)},0)==retired,"unknown kind");
    MockWifi late(policy);check(late.start(0)==ok,"late start");
    check(late.event({1,1,assoc},10)==retired,"event cannot bypass timeout");
    MockWifi stop(policy);check(stop.start(0)==ok&&ready(stop,1,1),"stop setup");
    stop.stop();stop.stop();unavailable(stop);
    check(stop.cleanup_complete(1,2)==ok&&stop.view().phase==LinkPhase::stopped,"stop no retry");
    MockWifi clock(policy);check(clock.start(10)==ok&&ready(clock,11,1),"clock setup");
    check(clock.poll(9)==LinkResult::unavailable,"clock regression");unavailable(clock);
    check(clock.cleanup_complete(1,12)==ok&&clock.view().phase==LinkPhase::faulted,"cleanup despite bad clock");
    check(clock.poll(13)==LinkResult::unavailable,"clock fault latched");
    MockWifi premature(policy);
    check(premature.start(10)==ok&&ready(premature,11,1),"premature cleanup setup");
    check(premature.cleanup_complete(1,9)==ignored,"premature ack cannot release on clock fault");
    check(premature.view().cleanup_required&&premature.view().phase==LinkPhase::retiring,"clock fault retires before ack");
    check(premature.cleanup_complete(1,12)==ok&&premature.view().phase==LinkPhase::faulted,"subsequent matching ack releases");
    constexpr auto max=std::numeric_limits<Tick>::max();
    MockWifi overflow(policy);check(overflow.start(max-9)==LinkResult::unavailable,"deadline overflow");
    check(overflow.view().phase==LinkPhase::faulted&&!overflow.view().cleanup_required,"no phantom ownership");
    MockWifi retry_overflow(policy);check(retry_overflow.start(max-10)==ok,"max deadline");
    check(retry_overflow.poll(max)==retired,"max expires");
    check(retry_overflow.cleanup_complete(1,max)==ok&&retry_overflow.view().phase==LinkPhase::faulted,"retry overflow");
    constexpr LinkPolicy invalid[]={{0,2,3,3},{10,0,3,3},{10,4,3,3},{10,2,3,0}};
    for(auto p:invalid){MockWifi x(p);check(x.view().phase==LinkPhase::faulted&&x.start(0)!=ok,"invalid policy");unavailable(x);}
    MockWifi stopped(policy);stopped.stop();check(stopped.start(0)!=ok,"stop before start");
    MockWifi backoff(policy);check(backoff.start(0)==ok,"backoff setup");
    backoff.notify_loss();check(backoff.cleanup_complete(1,0)==ok,"backoff cleanup");
    backoff.stop();check(backoff.poll(2)==ignored&&backoff.view().phase==LinkPhase::stopped,"stop cancels retry");
    constexpr auto wide=std::uint64_t{1}+(std::uint64_t{1}<<32);
    MockWifi compact(policy);
    check(compact.start(0)==ok&&compact.view().attempt==1,"compact attempt");
    check(compact.event({wide,1,assoc},0)==ignored,"wide attempt not aliased");
    check(compact.event({1,1,assoc},0)==ok&&compact.event({1,1,assoc},0)==ignored,"exact association replay");
    check(compact.event({1,2,ip},0)==ok&&compact.event({1,2,ip},0)==ignored,"exact IP replay");
    check(compact.event({1,wide,ip},0)==retired,"wide sequence not aliased");
    check(compact.cleanup_complete(wide,0)==ignored&&compact.cleanup_complete(1,0)==ok,"full-width cleanup");
    check(compact.poll(2)==ok&&compact.view().attempt==2&&compact.view().attempts_started==2,"count and attempt remain equal");
    check(compact.event({1,1,assoc},2)==ignored&&compact.event({2,1,assoc},2)==ok,"old attempt ignored");
    check(compact.event({2,1,ip},2)==retired,"conflicting association replay");
    static_assert(!std::is_copy_constructible_v<MockWifiIngress>);
    constexpr auto queued=WifiIngressResult::queued,lost=WifiIngressResult::lost;
    MockWifiIngress ingress(policy);
    check(ingress.start(0)==ok,"ingress start");
    check(ingress.post({1,1,assoc})==queued&&ingress.post({1,2,ip})==queued,"queue two observations");
    check(!ingress.observation()&&ingress.pending()==2,"no stale observation while pending");
    check(ingress.service(1)==ok&&ingress.pending()==1&&!ingress.observation(),"bounded one event service");
    check(ingress.service(2)==ok&&ingress.pending()==0,"drain IP");
    auto iv=ingress.observation();check(iv&&iv->link_token==1,"publish after drain");
    check(ingress.post({1,2,ip})==WifiIngressResult::ignored&&ingress.pending()==0,"exact ready replay not queued");
    iv=ingress.observation();check(iv&&iv->link_token==1,"replay preserves ready token");
    check(ingress.post({1,1,assoc})==WifiIngressResult::ignored&&ingress.pending()==0,"old positive replay not queued");
    check(ingress.service(2)==ignored,"no replay work");
    iv=ingress.observation();check(iv&&iv->link_token==1,"service preserves ready token");
    check(ingress.post({1,3,LinkEventKind::disconnected})==lost,"loss immediate");
    iv=ingress.observation();check(iv&&!iv->link_token&&iv->phase==LinkPhase::retiring,"loss revokes");
    check(ingress.cleanup_complete(1,false,3)==LinkResult::rejected,"no quiescence no release");
    check(ingress.service(50)==ignored&&ingress.phase()==LinkPhase::retiring,"no retry before quiescence");
    check(ingress.cleanup_complete(2,true,50)==ignored,"wrong cleanup");
    check(ingress.cleanup_complete(1,true,50)==ok,"matching quiescent release");
    check(ingress.service(52)==ok&&ingress.phase()==LinkPhase::connecting,"new attempt");
    check(ingress.post({1,3,LinkEventKind::disconnected})==WifiIngressResult::ignored,"attributed old loss ignored");
    check(ingress.post({1,2,ip})==WifiIngressResult::ignored,"old IP ignored");
    check(ingress.post({2,1,assoc})==queued&&ingress.post({2,2,ip})==queued,"new generation events");
    check(ingress.service(52)==ok&&ingress.service(52)==ok,"new generation drained");
    iv=ingress.observation();check(iv&&iv->link_token==2,"new token");
    check(ingress.post({wide,3,ip})==lost,"future wide attribution not aliased");
    iv=ingress.observation();check(iv&&!iv->link_token,"future revokes");
    MockWifiIngress full(policy);check(full.start(0)==ok,"overflow setup");
    for(unsigned i=0;i<4;++i)check(full.post({1,1,assoc})==queued,"bounded queue capacity");
    check(full.pending()==4&&full.post({1,2,ip})==lost&&full.pending()==0,"overflow drops all and retires");
    check(full.phase()==LinkPhase::retiring&&full.service(1)==ignored,"no positive resurrection");
    MockWifiIngress timeout(policy);check(timeout.start(0)==ok,"timeout setup");
    check(timeout.post({1,1,assoc})==queued&&timeout.post({1,2,ip})==queued,"queue before timeout");
    check(timeout.service(10)==retired&&timeout.pending()==0,"timeout evaluated first");
    MockWifiIngress ring(policy);check(ring.start(0)==ok,"ring setup");
    for(unsigned i=0;i<12;++i){
        check(ring.post({1,1,assoc})==queued,"ring post");
        check(ring.service(0)==(i==0?ok:ignored),"ring consume");
    }
    check(ring.post({1,2,ip})==queued&&ring.service(0)==ok,"ring wrap IP");
    ring.notify_loss();check(ring.phase()==LinkPhase::retiring&&ring.pending()==0,"unattributed loss");
    // Every physical head position and nonempty occupancy, with both
    // explicit loss and deadline retirement. Old slots must never be
    // consumed after logical clear, including across an attempt change.
    for(unsigned offset=0;offset<4;++offset){
        for(unsigned occupancy=1;occupancy<=4;++occupancy){
            for(bool deadline:{false,true}){
                MockWifiIngress x(policy);
                check(x.start(0)==ok,"discard matrix start");
                for(unsigned i=0;i<offset;++i){
                    check(x.post({1,1,assoc})==queued,"discard matrix advance");
                    check(x.service(0)==(i==0?ok:ignored),"discard matrix advance consume");
                }
                for(unsigned i=0;i<occupancy;++i)
                    check(x.post({1,1,assoc})==queued,"discard matrix fill");
                check(x.pending()==occupancy&&!x.observation(),"discard matrix occupied");
                if(deadline)check(x.service(10)==retired,"discard matrix deadline");
                else{x.notify_loss();check(x.phase()==LinkPhase::retiring,"discard matrix loss");}
                check(x.pending()==0&&x.phase()==LinkPhase::retiring,"discard matrix empty");
                check(x.service(10)==ignored&&x.pending()==0,"discard matrix no stale delivery");
                check(x.cleanup_complete(1,true,10)==ok,"discard matrix cleanup");
                check(x.service(12)==ok&&x.pending()==0&&x.phase()==LinkPhase::connecting,
                      "discard matrix new attempt");
                check(x.post({1,2,ip})==WifiIngressResult::ignored,"discard matrix old IP");
                check(x.service(12)==ignored&&x.phase()==LinkPhase::connecting,"discard matrix no phantom event");
                check(x.post({2,1,assoc})==queued&&x.post({2,2,ip})==queued,"discard matrix new events");
                check(x.service(12)==ok&&!x.observation()&&x.pending()==1,"discard matrix first new event");
                check(x.service(12)==ok&&x.pending()==0,"discard matrix last new event");
                auto const v=x.observation();
                check(v&&v->link_token==2&&v->attempt==2,"discard matrix only new token");
                check(x.service(12)==ignored&&x.pending()==0,"discard matrix no residual event");
            }
        }
    }
    MockWifiIngress ordering_queue(policy);check(ordering_queue.start(0)==ok,"conflict setup");
    check(ordering_queue.post({1,1,ip})==queued&&ordering_queue.post({1,1,assoc})==queued,"out of order queue");
    check(ordering_queue.service(0)==retired&&ordering_queue.pending()==0,"bad order retires and clears");
    MockWifiIngress stopped_queue(policy);check(stopped_queue.start(0)==ok&&stopped_queue.post({1,1,assoc})==queued,"stop setup");
    stopped_queue.stop();check(stopped_queue.pending()==0&&stopped_queue.phase()==LinkPhase::retiring,"stop clears");
    check(stopped_queue.cleanup_complete(1,true,0)==ok&&stopped_queue.phase()==LinkPhase::stopped,"stop quiescence");
    MockWifiIngress ambiguous(policy);check(ambiguous.start(0)==ok&&ambiguous.post({0,1,assoc})==lost,"zero attribution retires");
    MockWifiIngress clock_queue(policy);check(clock_queue.start(2)==ok&&clock_queue.post({1,1,assoc})==queued,"clock queue setup");
    check(clock_queue.start(1)==LinkResult::unavailable&&clock_queue.pending()==0&&clock_queue.phase()==LinkPhase::retiring,"clock fault clears queued events");
    MockWifiIngress ready_conflict(policy);
    check(ready_conflict.start(0)==ok&&ready_conflict.post({1,1,assoc})==queued&&
          ready_conflict.post({1,2,ip})==queued,"ready conflict setup");
    check(ready_conflict.service(0)==ok&&ready_conflict.service(0)==ok,"ready conflict drain");
    check(ready_conflict.post({1,2,assoc})==lost&&ready_conflict.pending()==0,"conflicting ready replay revokes immediately");
    iv=ready_conflict.observation();check(iv&&!iv->link_token&&iv->phase==LinkPhase::retiring,"conflict never republishes");
    MockWifiIngress ready_gap(policy);
    check(ready_gap.start(0)==ok&&ready_gap.post({1,1,assoc})==queued&&ready_gap.post({1,2,ip})==queued,"ready gap setup");
    check(ready_gap.service(0)==ok&&ready_gap.service(0)==ok,"ready gap drain");
    check(ready_gap.post({1,wide,ip})==lost&&ready_gap.phase()==LinkPhase::retiring,"wide ready sequence revokes immediately");
    MockWifiIngress backlog(policy);
    check(backlog.start(0)==ok&&backlog.post({1,1,assoc})==queued&&
          backlog.post({1,2,ip})==queued&&backlog.post({1,2,assoc})==queued,"queued conflicting tail");
    check(backlog.service(0)==ok&&backlog.service(0)==ok&&!backlog.observation(),"never publish before queued tail validated");
    check(backlog.service(0)==retired&&backlog.pending()==0,"queued conflict revokes before publication");
    static_assert(!std::is_copy_constructible_v<WifiRawInbox>);
    constexpr RawWifiNotice raw_assoc{RawWifiKind::association};
    constexpr RawWifiNotice raw_ip{RawWifiKind::ipv4,0x01020304U,0x00ffffffU,0x01020301U,true};
    WifiRawInbox raw;
    check(raw.take().status==RawWifiRead::empty,"raw empty");
    check(raw.post(raw_assoc)&&raw.post(raw_ip),"raw copied records");
    auto sample=raw.take();
    check(sample.status==RawWifiRead::notice&&sample.notice==raw_assoc,"raw association first");
    sample=raw.take();
    check(sample.status==RawWifiRead::notice&&sample.notice==raw_ip,"raw IPv4 tuple preserved");
    check(raw.take().status==RawWifiRead::empty,"raw drain");
    for(unsigned i=0;i<12;++i){
        check(raw.post(raw_ip),"raw wrap post");
        sample=raw.take();check(sample.status==RawWifiRead::notice&&sample.notice==raw_ip,"raw wrap read");
    }
    for(unsigned i=0;i<4;++i)check(raw.post(raw_assoc),"raw capacity");
    check(!raw.post(raw_ip)&&raw.take().status==RawWifiRead::lost,"raw overflow prioritizes loss");
    check(!raw.post(raw_assoc)&&raw.take().status==RawWifiRead::lost,"raw loss sticky");
    raw.retire();check(raw.take().status==RawWifiRead::lost,"raw retirement idempotent");
    for(auto invalid:{RawWifiNotice{RawWifiKind::loss},RawWifiNotice{RawWifiKind::ipv4},
        RawWifiNotice{RawWifiKind::association,1},RawWifiNotice{static_cast<RawWifiKind>(255)}}){
        WifiRawInbox x;check(x.post(raw_assoc)&&!x.post(invalid),"invalid raw notice retires");
        check(x.take().status==RawWifiRead::lost&&!x.post(raw_ip),"invalid cannot revive");
    }
    WifiRawInbox closed;check(closed.post(raw_assoc)&&closed.post(raw_ip),"raw queued before external loss");
    closed.retire();sample=closed.take();
    check(sample.status==RawWifiRead::lost&&sample.notice==RawWifiNotice{},"external loss discards pending records");
    static_assert(!std::is_copy_constructible_v<WifiRegistration>);
    // Enumerate success, known failure, missing handle, contradictory
    // handle and alias receipts, crossed with all removal outcomes.
    struct RegistrationFake {
        std::array<unsigned,2> mode{};
        std::array<bool,2> remove_ok{};
        std::array<int,2> tokens{};
        std::array<unsigned,2> added{},removed{};
        std::array<unsigned,2> removal_order{};
        unsigned removes{},retire_calls{};
        bool violation{};
        WifiAttachReceipt add(WifiHandlerLane lane) noexcept {
            auto const i=static_cast<std::size_t>(lane);
            ++added[i];
            if(mode[i]==1)return {};
            if(mode[i]==2)return {true,nullptr};
            if(mode[i]==3)return {false,&tokens[i]};
            if(mode[i]==4)return {true,&tokens[0]};
            if(mode[i]==5)return {false,&tokens[0]};
            return {true,&tokens[i]};
        }
        bool remove(WifiHandlerLane lane,void* handle) noexcept {
            auto const i=static_cast<std::size_t>(lane);
            if(!retire_calls||handle!=&tokens[i]||removed[i]||removes>=2)violation=true;
            else removal_order[removes]=static_cast<unsigned>(i);
            ++removed[i];++removes;
            return remove_ok[i];
        }
        void retire() noexcept {++retire_calls;}
    };
    constexpr auto attached=WifiRegistrationPhase::attached,closed_phase=WifiRegistrationPhase::closed,
        quarantine=WifiRegistrationPhase::quarantined;
    for(unsigned first_mode=0;first_mode<4;++first_mode){
        for(unsigned second_mode=0;second_mode<6;++second_mode){
            for(unsigned mask=0;mask<4;++mask){
                RegistrationFake f{{first_mode,second_mode},{(mask&1U)!=0,(mask&2U)!=0}};
                WifiRegistration owner;
                auto phase=owner.attach(f);
                bool const full_success=first_mode==0&&second_mode==0;
                bool const alias=first_mode==0&&second_mode>=4;
                bool const remove_first=first_mode==0&&!alias;
                bool const remove_second=full_success;
                bool const ambiguous=first_mode>=2||(first_mode==0&&second_mode>=2);
                bool const failed_remove=(remove_first&&!f.remove_ok[0])||(remove_second&&!f.remove_ok[1]);
                check((phase==attached)==full_success,"registration exact acquisition");
                check(f.added[0]==1&&f.added[1]==(first_mode==0?1U:0U),"no second add after first failure");
                check(owner.attach(f)==phase&&f.added[0]==1,"one-shot attach");
                phase=owner.close(f);
                check(phase==(ambiguous||failed_remove?quarantine:closed_phase),"registration terminal disposition");
                auto const expected_mask=((first_mode>=2||alias||(remove_first&&!f.remove_ok[0]))?1U:0U)|
                    (((first_mode==0&&second_mode>=2)||(remove_second&&!f.remove_ok[1]))?2U:0U);
                check(owner.uncertain_lanes()==expected_mask,"precise permanent uncertainty mask");
                check(f.removed[0]==(remove_first?1U:0U)&&f.removed[1]==(remove_second?1U:0U)&&!f.violation,"exact known handles and retire before removal");
                check(!full_success||(f.removal_order[0]==1&&f.removal_order[1]==0),"reverse removal order");
                auto const count=f.removes;
                check(owner.close(f)==phase&&owner.attach(f)==phase&&f.removes==count&&f.retire_calls==1&&owner.uncertain_lanes()==expected_mask,"terminal no retry");
            }
        }
    }
    RegistrationFake never_started{};
    WifiRegistration unused;
    check(unused.close(never_started)==closed_phase&&unused.attach(never_started)==closed_phase&&
          never_started.added[0]==0&&never_started.retire_calls==1,"close before attach");
    static_assert(!std::is_copy_constructible_v<WifiDrainFence>);
    constexpr auto fence_pending=WifiFencePhase::pending,fence_observed=WifiFencePhase::observed,
        fence_failed=WifiFencePhase::failed;
    for(unsigned bits=0;bits<4;++bits){
        WifiDrainFence fence;
        bool const admitted=bits==3;
        check(fence.arm(7,10,20,(bits&1U)!=0,(bits&2U)!=0)==admitted,"independent fence prerequisites");
        check(fence.phase()==(admitted?fence_pending:fence_failed),"fence prerequisite disposition");
        check(!fence.arm(8,10,20,true,true),"one shot fence");
        fence.marker(7);fence.post_result(true);
        check(fence.poll(10)==(admitted?fence_observed:fence_failed),"failed prerequisites cannot revive");
    }
    for(bool early:{false,true}){
        for(bool success:{false,true}){
            WifiDrainFence fence;
            fence.marker(7);
            check(fence.arm(7,10,20,true,true),"fence setup");
            check(fence.poll(10)==fence_pending,"pre-arm marker ignored");
            fence.marker(6);fence.marker(8);
            check(fence.poll(11)==fence_pending,"wrong marker ignored");
            if(early)fence.marker(7);
            check(fence.poll(12)==fence_pending,"no observation before successful post");
            fence.post_result(success);
            if(!early&&success)check(fence.poll(13)==fence_pending,"post alone insufficient");
            if(!early)fence.marker(7);
            fence.marker(7);
            check(fence.poll(14)==(success?fence_observed:fence_failed),"exact ordered marker and post");
            fence.cancel();
            check(fence.poll(21)==(success?fence_observed:fence_failed),"historical terminal result");
        }
    }
    for(auto id:{0,-1}){
        WifiDrainFence invalid;
        check(!invalid.arm(id,0,10,true,true)&&invalid.phase()==fence_failed,"invalid marker id");
    }
    WifiDrainFence elapsed;
    check(!elapsed.arm(1,10,10,true,true)&&elapsed.phase()==fence_failed,"invalid deadline");
    WifiDrainFence timeout_fence;
    check(timeout_fence.arm(1,0,10,true,true),"timeout fence setup");
    timeout_fence.post_result(true);timeout_fence.marker(1);
    check(timeout_fence.poll(10)==fence_failed,"inclusive fence timeout even with marker");
    WifiDrainFence clock_fence;
    check(clock_fence.arm(1,4,10,true,true)&&clock_fence.poll(3)==fence_failed,"clock regression");
    WifiDrainFence duplicate_post;
    check(duplicate_post.arm(1,0,10,true,true),"duplicate post setup");
    duplicate_post.post_result(true);duplicate_post.post_result(true);duplicate_post.marker(1);
    check(duplicate_post.poll(1)==fence_failed,"contradictory second receipt fails closed");
    WifiDrainFence cancelled_fence;
    check(cancelled_fence.arm(1,0,10,true,true),"cancel fence setup");
    cancelled_fence.cancel();cancelled_fence.marker(1);cancelled_fence.post_result(true);
    check(cancelled_fence.poll(1)==fence_failed,"late callback after cancel cannot revive");
    static_assert(!std::is_copy_constructible_v<WifiMarkerIds<3>>);
    WifiMarkerIds<3> ids;
    auto const marker1=ids.reserve(),marker2=ids.reserve(),marker3=ids.reserve();
    check(marker1==1&&marker2==2&&marker3==3,"positive distinct marker IDs");
    for(unsigned i=0;i<8;++i)check(ids.reserve()==0,"exhaustion permanent");
    WifiDrainFence old_marker,new_marker,failed_marker;
    check(old_marker.arm(marker1,0,10,true,true),"old marker arm");
    old_marker.post_result(false);
    check(new_marker.arm(marker2,0,10,true,true),"new marker arm");
    new_marker.marker(marker1);new_marker.post_result(true);
    check(new_marker.poll(1)==fence_pending,"old marker cannot alias");
    new_marker.marker(marker2);
    check(new_marker.poll(2)==fence_observed,"new exact marker");
    check(failed_marker.arm(marker3,0,10,true,true),"last marker arm");
    failed_marker.cancel();
    WifiDrainFence exhausted;
    check(!exhausted.arm(ids.reserve(),0,10,true,true)&&exhausted.phase()==fence_failed,"exhausted allocator fails closed");
    constexpr WifiIpv4Tuple expected_ip{0x01020304U,0x00ffffffU,0x01020301U};
    for(unsigned mask=0;mask<16;++mask){
        WifiHealthSample health{(mask&1U)!=0,(mask&2U)!=0,(mask&4U)!=0,(mask&8U)!=0,expected_ip};
        check(inspect_wifi_health(expected_ip,health)==(mask==15?WifiHealthVerdict::no_contradiction:WifiHealthVerdict::revoke),"all health observations necessary");
    }
    for(auto tuple:{WifiIpv4Tuple{},WifiIpv4Tuple{1,expected_ip.netmask,expected_ip.gateway},
        WifiIpv4Tuple{expected_ip.address,1,expected_ip.gateway},WifiIpv4Tuple{expected_ip.address,expected_ip.netmask,1}}){
        check(inspect_wifi_health(expected_ip,{true,true,true,true,tuple})==WifiHealthVerdict::revoke,"changed IP tuple retires");
    }
    check(inspect_wifi_health({},{true,true,true,true,{}})==WifiHealthVerdict::revoke,"zero expected IP not live");
    static_assert(!std::is_copy_constructible_v<MockWifiSupervision>);
    constexpr auto consistent=WifiHealthVerdict::no_contradiction;
    auto establish=[&](MockWifiSupervision& x,Tick t,std::uint64_t attempt){
        return x.post({attempt,1,assoc})==queued&&x.post({attempt,2,ip},expected_ip)==queued&&
            !x.service(t);
    };
    auto evidence=[&](std::uint64_t attempt,Tick t){
        return WifiHealthEvidence{attempt,t,t,expected_ip,consistent};
    };
    auto no_token=[](std::optional<LinkView> const& v){return v&&!v->link_token;};
    MockWifiSupervision supervised(policy,5);
    check(supervised.start(0)==ok&&establish(supervised,0,1),"supervised attributed setup");
    auto sv=supervised.service(0,evidence(1,0));
    check(sv&&sv->link_token==1,"first attributed health and readiness");
    check(supervised.post({1,2,ip},expected_ip)==WifiIngressResult::ignored,"exact ready tuple replay");
    sv=supervised.service(3,evidence(1,0));
    check(sv&&sv->link_token==1,"same sample does not renew");
    check(no_token(supervised.service(5,evidence(1,5))),"deadline cannot revive even fresh sample");
    check(supervised.cleanup_complete(1,false,5)==LinkResult::rejected,"still requires cleanup");
    check(supervised.cleanup_complete(1,true,5)==ok,"matching cleanup");
    sv=supervised.service(7);
    check(sv&&sv->phase==LinkPhase::connecting&&sv->attempt==2,"new owned generation");
    check(supervised.post({1,2,ip},WifiIpv4Tuple{})==WifiIngressResult::ignored,"old tuple irrelevant");
    check(establish(supervised,7,2),"new attributed setup");
    check(no_token(supervised.service(7,evidence(1,7))),"old generation health cannot authorize new");
    for(unsigned mode=0;mode<9;++mode){
        MockWifiSupervision x(policy,5);
        check(x.start(0)==ok&&establish(x,0,1),"bad sample setup");
        auto e=evidence(1,0);
        switch(mode){
        case 0:e.attempt=0;break;
        case 1:e.attempt=std::uint64_t{1}+(std::uint64_t{1}<<32);break;
        case 2:e.expected.address=1;break;
        case 3:e.verdict=WifiHealthVerdict::revoke;break;
        case 4:e.started=1;break;
        case 5:e.finished=1;break;
        case 6:e.verdict=static_cast<WifiHealthVerdict>(255);break;
        default:break;
        }
        auto result=mode==7?x.service(0):mode==8?x.service(5,e):x.service(0,e);
        check(no_token(result)&&result->phase==LinkPhase::retiring,"missing or invalid first sample retires");
        check(no_token(x.service(5,evidence(1,5))),"invalid sample cannot resurrect");
    }
    MockWifiSupervision refreshed(policy,5);
    check(refreshed.start(0)==ok&&establish(refreshed,0,1),"renew setup");
    sv=refreshed.service(0,evidence(1,0));
    check(sv&&sv->link_token==1,"renew first");
    auto interval=evidence(1,3);interval.finished=4;
    sv=refreshed.service(4,interval);
    check(sv&&sv->link_token==1,"bounded interval renew before expiry");
    sv=refreshed.service(7);
    check(sv&&sv->link_token==1,"bound based on start not delivery");
    check(no_token(refreshed.service(8)),"interval expires from start");
    MockWifiSupervision backwards(policy,5);
    check(backwards.start(0)==ok&&establish(backwards,0,1),"sample order setup");
    sv=backwards.service(2,evidence(1,2));check(sv&&sv->link_token==1,"sample order ready");
    check(no_token(backwards.service(3,evidence(1,1))),"older sample cannot change lease");
    MockWifiSupervision tuple_conflict(policy,5);
    check(tuple_conflict.start(0)==ok&&establish(tuple_conflict,0,1),"tuple conflict setup");
    sv=tuple_conflict.service(0,evidence(1,0));check(sv&&sv->link_token==1,"tuple conflict ready");
    check(tuple_conflict.post({1,2,ip},WifiIpv4Tuple{1,0,0})==lost,"conflicting ready tuple immediate loss");
    check(no_token(tuple_conflict.service(1,evidence(1,1))),"health cannot hide tuple conflict");
    MockWifiSupervision missing_tuple(policy,5);
    check(missing_tuple.start(0)==ok&&missing_tuple.post({1,2,ip})==lost,"IP requires attributed tuple");
    MockWifiSupervision negative(policy,5);
    check(negative.start(0)==ok&&establish(negative,0,1),"negative health setup");
    sv=negative.service(0,evidence(1,0));check(sv&&sv->link_token==1,"negative health ready");
    auto contradiction=evidence(1,1);contradiction.verdict=WifiHealthVerdict::revoke;
    check(no_token(negative.service(1,contradiction)),"negative evidence revokes before deadline");
    MockWifiSupervision raw_loss(policy,5);
    check(raw_loss.start(0)==ok&&establish(raw_loss,0,1),"external loss setup");
    sv=raw_loss.service(0,evidence(1,0));check(sv&&sv->link_token==1,"external loss ready");
    raw_loss.notify_loss();check(no_token(raw_loss.service(1,evidence(1,1))),"external loss cannot be masked");
    MockWifiSupervision no_attribution(policy,5);
    check(no_attribution.start(0)==ok&&no_token(no_attribution.service(0,evidence(1,0))),"health alone cannot produce readiness");
    MockWifiSupervision invalid_age(policy,0);
    check(invalid_age.start(0)==LinkResult::unavailable,"zero supervision age rejected");
    constexpr auto near_max=std::numeric_limits<Tick>::max()-10;
    MockWifiSupervision overflow_health(policy,20);
    check(overflow_health.start(near_max)==ok&&establish(overflow_health,near_max,1),"near max health setup");
    check(no_token(overflow_health.service(near_max,evidence(1,near_max))),"health deadline cannot wrap");
    MockWifiSupervision before_attempt(policy,10);
    check(before_attempt.start(5)==ok&&establish(before_attempt,5,1),"later attempt setup");
    check(no_token(before_attempt.service(5,evidence(1,4))),"sample started before current attempt revoked");
    MockWifiSupervision rotated_time(policy,10);
    check(rotated_time.start(0)==ok&&establish(rotated_time,0,1),"rotated time setup");
    sv=rotated_time.service(0,evidence(1,0));check(sv&&sv->link_token==1,"rotated time ready");
    rotated_time.notify_loss();
    check(rotated_time.cleanup_complete(1,true,3)==ok,"rotated time cleanup");
    sv=rotated_time.service(5);check(sv&&sv->attempt==2&&sv->phase==LinkPhase::connecting,"rotated time new attempt");
    check(establish(rotated_time,5,2),"rotated time new setup");
    check(no_token(rotated_time.service(5,evidence(2,4))),"relabeled old timestamp cannot authorize");
    MockWifiSupervision overlap(policy,10);
    check(overlap.start(0)==ok&&establish(overlap,0,1),"overlap setup");
    auto long_query=evidence(1,0);long_query.finished=4;
    sv=overlap.service(4,long_query);check(sv&&sv->link_token==1,"first query interval");
    auto overlap_query=evidence(1,3);overlap_query.finished=5;
    check(no_token(overlap.service(5,overlap_query)),"overlapping query interval rejected");
    MockWifiSupervision replay_finish(policy,10);
    check(replay_finish.start(0)==ok&&establish(replay_finish,0,1),"replay finish setup");
    sv=replay_finish.service(4,long_query);check(sv&&sv->link_token==1,"first replay interval");
    sv=replay_finish.service(5,long_query);check(sv&&sv->link_token==1,"exact interval replay");
    auto altered=long_query;altered.finished=5;
    check(no_token(replay_finish.service(5,altered)),"changed finish with identical start rejected");
    MockWifiSupervision adjacent(policy,10);
    check(adjacent.start(0)==ok&&establish(adjacent,0,1),"adjacent setup");
    sv=adjacent.service(4,long_query);check(sv&&sv->link_token==1,"adjacent first");
    auto adjacent_query=evidence(1,4);adjacent_query.finished=5;
    sv=adjacent.service(5,adjacent_query);check(sv&&sv->link_token==1,"adjacent nonoverlap accepted");
    check(no_token(adjacent.service(14)),"adjacent expires");
    MockWifiSupervision queued_negative(policy,10);
    check(queued_negative.start(0)==ok&&queued_negative.post({1,1,assoc})==queued&&
        queued_negative.post({1,2,ip},expected_ip)==queued&&queued_negative.post({1,1,assoc})==queued,"queued health setup");
    check(!queued_negative.service(0),"queued assoc pending");
    auto queued_bad=evidence(1,0);queued_bad.verdict=WifiHealthVerdict::revoke;
    sv=queued_negative.service(0,queued_bad);
    check(no_token(sv)&&sv->phase==LinkPhase::retiring,"contradiction not hidden by pending tail");
    check(no_token(queued_negative.service(1,evidence(1,1))),"queued contradiction cannot resurrect");
    MockWifiSupervision queued_positive(policy,10);
    check(queued_positive.start(0)==ok&&queued_positive.post({1,1,assoc})==queued&&
        queued_positive.post({1,2,ip},expected_ip)==queued&&queued_positive.post({1,1,assoc})==queued,"queued positive setup");
    check(!queued_positive.service(0,evidence(1,0))&&!queued_positive.service(0,evidence(1,0)),"positive not banked before drain");
    check(no_token(queued_positive.service(0)),"requires new sample when publishable");
    static_assert(!std::is_copy_constructible_v<WifiStopWitness>);
    struct StopFake {
        bool sta{true},stop_ok{true},down_first{true},down_second{true};
        WifiDhcpObservation status{WifiDhcpObservation::initial};
        unsigned modes{},stops{},downs{},dhcps{};
        bool sta_only() noexcept {++modes;return sta;}
        bool stop() noexcept {++stops;return stop_ok;}
        bool netif_down() noexcept {return (++downs%2U)?down_first:down_second;}
        WifiDhcpObservation dhcp() noexcept {++dhcps;return status;}
    };
    constexpr auto waiting=WifiStopPhase::waiting,observed_down=WifiStopPhase::observed_down,
        stop_failed=WifiStopPhase::failed;
    for(unsigned mask=0;mask<8;++mask){
        StopFake f;f.sta=(mask&2U)!=0;f.stop_ok=(mask&4U)!=0;
        WifiStopWitness stop;
        bool const exclusive=(mask&1U)!=0;
        auto phase=stop.request(f,1,10,exclusive);
        check(phase==(mask==7?waiting:stop_failed),"exclusive STA successful stop only");
        check(f.modes==(exclusive?1U:0U)&&f.stops==((mask&3U)==3U?1U:0U),"no unexpected stop side effect");
        check(stop.request(f,2,10,true)==phase&&f.stops<=1,"no duplicate stop request");
    }
    for(unsigned mask=0;mask<4;++mask){
        for(auto dhcp:{WifiDhcpObservation::initial,WifiDhcpObservation::started,
                      WifiDhcpObservation::stopped,WifiDhcpObservation::unknown,
                      static_cast<WifiDhcpObservation>(255)}){
            StopFake f;f.down_first=(mask&1U)!=0;f.down_second=(mask&2U)!=0;f.status=dhcp;
            WifiStopWitness stop;check(stop.request(f,0,10,true)==waiting,"down state setup");
            bool const inactive=dhcp==WifiDhcpObservation::initial||dhcp==WifiDhcpObservation::stopped;
            auto const expected=!(mask&1U)?waiting:
                inactive?(mask==3?observed_down:waiting):
                dhcp==WifiDhcpObservation::started?waiting:stop_failed;
            check(stop.poll(f,1)==expected,"down and DHCP observation only");
            check(f.dhcps==((mask&1U)?1U:0U)&&f.downs==(!(mask&1U)?1U:inactive?2U:1U),"bounded read order");
        }
    }
    StopFake eventual;eventual.status=WifiDhcpObservation::started;
    WifiStopWitness draining;check(draining.request(eventual,0,10,true)==waiting,"stop wait setup");
    check(draining.poll(eventual,1)==waiting,"DHCP still running");
    eventual.status=WifiDhcpObservation::initial;
    eventual.downs=0;
    check(draining.poll(eventual,2)==observed_down,"default netif stop resets DHCP to INIT");
    auto const reads=eventual.downs;
    check(draining.poll(eventual,10)==observed_down&&eventual.downs==reads,"terminal historical observation");
    StopFake timed;WifiStopWitness deadline_stop;
    check(deadline_stop.request(timed,0,10,true)==waiting&&deadline_stop.poll(timed,10)==stop_failed&&timed.downs==0,"inclusive stop deadline");
    WifiStopWitness regressed_stop;
    check(regressed_stop.request(timed,5,10,true)==waiting&&regressed_stop.poll(timed,4)==stop_failed,"stop time regression");
    WifiStopWitness cancelled_stop;
    check(cancelled_stop.request(timed,0,10,true)==waiting,"cancel setup");
    cancelled_stop.cancel();check(cancelled_stop.poll(timed,1)==stop_failed,"cancel never revives");
    WifiStopWitness bad_deadline;
    auto const before_stops=timed.stops;
    check(bad_deadline.request(timed,10,10,true)==stop_failed&&timed.stops==before_stops,"no stop for invalid deadline");
    static_assert(!std::is_copy_constructible_v<WifiTeardown>);
    struct TeardownFake {
        bool attached{true},close_ok{true},marker_close_ok{true};
        WifiStopPhase stop_request{WifiStopPhase::waiting},stop_poll{WifiStopPhase::observed_down};
        WifiFencePhase marker_begin{WifiFencePhase::pending},marker_poll{WifiFencePhase::observed};
        unsigned closes{},requests{},stop_polls{},begins{},marker_polls{},marker_closes{};
        bool order_bad{};
        bool handlers_attached() noexcept {return attached;}
        WifiRegistrationPhase close_handlers() noexcept {
            ++closes;attached=false;return close_ok?WifiRegistrationPhase::closed:WifiRegistrationPhase::quarantined;
        }
        WifiStopPhase request_stop(std::uint64_t,std::uint64_t) noexcept {
            if(closes!=1||!close_ok||attached)order_bad=true;
            ++requests;return stop_request;
        }
        WifiStopPhase poll_stop(std::uint64_t) noexcept {++stop_polls;return stop_poll;}
        WifiFencePhase begin_marker(std::uint64_t,std::uint64_t) noexcept {
            if(!stop_polls||stop_poll!=WifiStopPhase::observed_down)order_bad=true;
            ++begins;return marker_begin;
        }
        WifiFencePhase poll_marker(std::uint64_t) noexcept {++marker_polls;return marker_poll;}
        bool close_marker() noexcept {++marker_closes;return marker_close_ok;}
    };
    using TP=WifiTeardownPhase;
    auto start_teardown=[](WifiTeardown& t,TeardownFake& f){
        return t.begin(f,7,0,10,true,true)==TP::checking_handlers&&
            t.poll(f,1)==TP::stopping;
    };
    for(unsigned bits=0;bits<64;++bits){
        TeardownFake f;f.attached=(bits&1U)!=0;f.close_ok=(bits&2U)!=0;
        f.stop_request=(bits&4U)?WifiStopPhase::waiting:WifiStopPhase::failed;
        WifiTeardown t;
        auto const phase=t.begin(f,(bits&8U)?1U:0U,0,10,(bits&16U)!=0,(bits&32U)!=0);
        bool const eligible=(bits&59U)==59U;
        check(phase==(eligible?TP::checking_handlers:TP::failed),"teardown initial gates");
        check(f.closes==1&&f.requests==0,"no stop before post-close clock check");
        check(t.begin(f,1,0,10,true,true)==phase&&f.closes==1,"no repeated teardown request");
        check(t.poll(f,1)==(bits==63?TP::stopping:TP::failed),"stop request result");
        check(f.requests==(eligible?1U:0U)&&!f.order_bad,"exact close then stop");
    }
    for(unsigned bits=0;bits<16;++bits){
        TeardownFake f;WifiTeardown t;
        check(start_teardown(t,f),"receipt setup");
        check(t.confirm_producers(f,{7,1,true,true},1)==TP::stopping&&f.begins==0,"cannot skip stop observation");
        check(t.poll(f,2)==TP::awaiting_producers,"stop observation not drain");
        auto const phase=t.confirm_producers(f,{(bits&1U)?7U:8U,(bits&2U)?3U:2U,
            (bits&4U)!=0,(bits&8U)!=0},3);
        check(phase==(bits==15?TP::draining:TP::failed)&&f.begins==(bits==15?1U:0U),"receipt gates");
        check(t.confirm_producers(f,{7,3,true,true},3)==phase,"receipt cannot restart");
    }
    for(unsigned bits=0;bits<8;++bits){
        TeardownFake f;WifiTeardown t;
        f.marker_begin=(bits&1U)?WifiFencePhase::pending:WifiFencePhase::failed;
        f.marker_poll=(bits&2U)?WifiFencePhase::observed:WifiFencePhase::failed;
        f.marker_close_ok=(bits&4U)!=0;
        check(start_teardown(t,f)&&t.poll(f,2)==TP::awaiting_producers,"marker setup");
        auto phase=t.confirm_producers(f,{7,3,true,true},3);
        if(phase==TP::draining)phase=t.poll(f,4);
        check(phase==(bits==7?TP::checking_close:TP::failed)&&f.marker_closes==1,"marker close on all outcomes");
        phase=t.poll(f,5);
        check(phase==(bits==7?TP::sequence_complete:TP::failed)&&f.marker_closes==1&&!f.order_bad,"post-close check");
        t.cancel(f);check(t.poll(f,10)==phase&&f.marker_closes==1,"terminal no retry");
    }
    for(unsigned stage=0;stage<6;++stage){
        TeardownFake f;WifiTeardown t;
        if(stage>0)check(t.begin(f,1,0,10,true,true)==TP::checking_handlers,"cancel begin");
        if(stage>1)check(t.poll(f,1)==TP::stopping,"cancel stop request");
        if(stage>2)check(t.poll(f,2)==TP::awaiting_producers,"cancel down");
        if(stage>3)check(t.confirm_producers(f,{1,3,true,true},3)==TP::draining,"cancel drain");
        if(stage>4)check(t.poll(f,4)==TP::checking_close,"cancel closed");
        t.cancel(f);t.cancel(f);
        check(t.poll(f,5)==TP::failed&&f.closes==1&&f.requests==(stage>=2?1U:0U)&&
            f.marker_closes==(stage>=4?1U:0U),"cancel terminal at each stage");
    }
    TeardownFake late_close;WifiTeardown tlate;
    check(start_teardown(tlate,late_close)&&tlate.poll(late_close,2)==TP::awaiting_producers,"late close setup");
    check(tlate.confirm_producers(late_close,{7,3,true,true},3)==TP::draining&&tlate.poll(late_close,9)==TP::checking_close,"late close observation");
    check(tlate.poll(late_close,10)==TP::failed&&late_close.marker_closes==1,"post-close deadline");
    TeardownFake clock_teardown;WifiTeardown tclock;
    check(tclock.begin(clock_teardown,1,4,10,true,true)==TP::checking_handlers&&tclock.poll(clock_teardown,3)==TP::failed&&
        clock_teardown.requests==0,"teardown clock regression before stop");
    TeardownFake expired_producer;WifiTeardown texpired;
    check(start_teardown(texpired,expired_producer)&&texpired.poll(expired_producer,2)==TP::awaiting_producers,"producer expiry setup");
    check(texpired.confirm_producers(expired_producer,{7,10,true,true},10)==TP::failed&&expired_producer.begins==0,"producer expiry no marker");
    TeardownFake expired_handlers;WifiTeardown thandlers;
    check(thandlers.begin(expired_handlers,1,0,10,true,true)==TP::checking_handlers,"handler expiry setup");
    check(thandlers.poll(expired_handlers,10)==TP::failed&&expired_handlers.requests==0,"expired handler close cannot start stop");
    TeardownFake stop_failed_fake;WifiTeardown tfail;
    check(start_teardown(tfail,stop_failed_fake),"stop poll failure setup");
    stop_failed_fake.stop_poll=WifiStopPhase::failed;
    check(tfail.poll(stop_failed_fake,2)==TP::failed&&stop_failed_fake.begins==0,"stop failure never begins marker");
    TeardownFake wait_fake;WifiTeardown twait;
    check(start_teardown(twait,wait_fake),"stop wait setup");
    wait_fake.stop_poll=WifiStopPhase::waiting;
    check(twait.poll(wait_fake,2)==TP::stopping&&twait.confirm_producers(wait_fake,{7,2,true,true},2)==TP::stopping&&
        wait_fake.begins==0,"still waiting cannot accept producer receipt");
    wait_fake.stop_poll=WifiStopPhase::observed_down;
    check(twait.poll(wait_fake,3)==TP::awaiting_producers,"later stop observation");
    WifiRawInbox start_raw;
    constexpr RawWifiNotice raw_start{RawWifiKind::sta_start};
    check(start_raw.post(raw_start),"raw start accepted without payload");
    check(start_raw.post(raw_assoc),"raw association after start");
    auto start_sample=start_raw.take();
    check(start_sample.status==RawWifiRead::notice&&start_sample.notice==raw_start,"raw start ordering");
    check(start_raw.take().notice==raw_assoc,"raw association ordering retained");
    check(!start_raw.post({RawWifiKind::sta_start,1})&&start_raw.take().status==RawWifiRead::lost,"malformed start sticky loss");
    WifiRawInbox startup_snapshot;
    check(startup_snapshot.take_start_only()==RawWifiRead::empty,"startup snapshot empty");
    for(unsigned i=0;i<9;++i){
        check(startup_snapshot.post(raw_start)&&startup_snapshot.take_start_only()==RawWifiRead::notice,"singleton startup snapshot across wrap");
        check(startup_snapshot.take().status==RawWifiRead::empty,"startup snapshot consumed exactly once");
    }
    for(auto first:{raw_start,raw_assoc,raw_ip}){
        for(auto second:{raw_start,raw_assoc,raw_ip}){
            WifiRawInbox pair;
            check(pair.post(first)&&pair.post(second),"mixed snapshot setup");
            check(pair.take_start_only()==RawWifiRead::lost,"multiple pending events are ambiguous");
            check(pair.take().status==RawWifiRead::lost&&!pair.post(raw_start),"ambiguous snapshot sticky");
        }
    }
    for(auto non_start:{raw_assoc,raw_ip}){
        WifiRawInbox unexpected;
        check(unexpected.post(non_start)&&unexpected.take_start_only()==RawWifiRead::lost,"singleton non-start rejected");
        check(!unexpected.post(raw_start)&&unexpected.take_start_only()==RawWifiRead::lost,"non-start cannot revive");
    }
    // The scalar accessors are equivalent to the serialized owner's view,
    // including stopped/faulted ownership and all retry generations.
    auto parity=[](MockWifi const& owner){
        auto const view=owner.view();
        check(owner.phase()==view.phase&&owner.attempt()==view.attempt&&
            owner.cleanup_required()==view.cleanup_required,"scalar owner parity");
    };
    for(bool expire:{false,true}){
        MockWifi owner(policy);
        parity(owner);
        check(owner.start(0)==ok,"scalar start");parity(owner);
        check(owner.event({1,1,assoc},1)==ok,"scalar associated");parity(owner);
        if(expire)check(owner.poll(10)==retired,"scalar expiry");
        else{
            check(owner.event({1,2,ip},2)==ok,"scalar IP");parity(owner);
            owner.notify_loss();
        }
        parity(owner);
        check(owner.cleanup_complete(1,10)==ok,"scalar cleanup");parity(owner);
        check(owner.poll(12)==ok,"scalar retry");parity(owner);
        owner.stop();parity(owner);
        check(owner.cleanup_complete(2,12)==ok,"scalar stop cleanup");parity(owner);
    }
    MockWifi scalar_fault(policy);
    check(scalar_fault.start(5)==ok,"scalar fault start");parity(scalar_fault);
    check(scalar_fault.poll(4)==LinkResult::unavailable,"scalar clock fault");parity(scalar_fault);
    check(scalar_fault.cleanup_complete(1,5)==ok,"scalar fault cleanup");parity(scalar_fault);
    // Independently enumerate whole-width attempt, sequence and kind at
    // each ingress stage. Publication remains blocked until queue drain.
    for(unsigned stage=0;stage<5;++stage){
        for(auto a:{std::uint64_t{0},std::uint64_t{1},std::uint64_t{2},wide}){
            for(auto seq:{std::uint64_t{0},std::uint64_t{1},std::uint64_t{2},wide}){
                for(auto kind:{assoc,ip,LinkEventKind::disconnected,static_cast<LinkEventKind>(255)}){
                    MockWifiIngress x(policy);
                    if(stage>0)check(x.start(0)==ok,"scalar matrix start");
                    if(stage>=2)check(x.post({1,1,assoc})==queued&&x.service(0)==ok,"scalar matrix assoc");
                    if(stage>=3)check(x.post({1,2,ip})==queued&&x.service(0)==ok,"scalar matrix ready");
                    if(stage==4)x.notify_loss();
                    auto const before=x.observation();
                    check(before.has_value(),"scalar matrix initially drained");
                    auto expected=WifiIngressResult::unavailable;
                    if(stage>=1&&stage<=3){
                        if(a!=1||!seq||(kind!=assoc&&kind!=ip))expected=lost;
                        else if(stage==3)expected=(seq<2||(seq==2&&kind==ip))?
                            WifiIngressResult::ignored:lost;
                        else expected=queued;
                    }
                    check(x.post({a,seq,kind})==expected,"scalar matrix disposition");
                    check(x.pending()==(expected==queued?1U:0U),"scalar matrix queue count");
                    auto const after=x.observation();
                    if(expected==queued)check(!after,"scalar matrix no publication with pending");
                    else if(expected==lost)check(after&&after->phase==LinkPhase::retiring&&
                        !after->link_token&&after->cleanup_required,"scalar matrix loss revokes");
                    else check(after&&before&&after->phase==before->phase&&
                        after->attempt==before->attempt&&after->link_token==before->link_token&&
                        after->cleanup_required==before->cleanup_required,"scalar matrix no mutation");
                }
            }
        }
    }
    // Direct owner transition matrix against the prior subtraction reference.
    constexpr std::uint64_t event_sequences[]{0,1,2,3,4,
        0x100000001ULL,0x100000002ULL,std::numeric_limits<std::uint64_t>::max()};
    constexpr LinkEventKind event_kinds[]{assoc,ip,LinkEventKind::ip_changed,
        LinkEventKind::disconnected,LinkEventKind::failed,static_cast<LinkEventKind>(255)};
    for(std::uint64_t stage=0;stage<3;++stage) for(auto seq:event_sequences) for(auto kind:event_kinds){
        MockWifi owner(policy);
        bool setup=owner.start(0)==ok;
        if(stage>=1)setup=setup&&owner.event({1,1,assoc},0)==ok;
        if(stage>=2)setup=setup&&owner.event({1,2,ip},0)==ok;
        check(setup,"direct sequence matrix setup");
        auto expected=retired;
        auto phase=stage==0?LinkPhase::connecting:stage==1?LinkPhase::associated:LinkPhase::ip_ready;
        if(seq!=0){
            if(seq<stage||(seq==stage&&((stage==1&&kind==assoc)||(stage==2&&kind==ip))))expected=ignored;
            else if(seq>stage&&seq-stage==1){
                if(stage==0&&kind==assoc){expected=ok;phase=LinkPhase::associated;}
                if(stage==1&&kind==ip){expected=ok;phase=LinkPhase::ip_ready;}
            }
        }
        if(expected==retired)phase=LinkPhase::retiring;
        check(owner.event({1,seq,kind},0)==expected,"direct sequence reference disposition");
        auto const view=owner.view();
        check(view.phase==phase&&view.cleanup_required&&view.attempt==1&&
            view.association==(phase==LinkPhase::associated||phase==LinkPhase::ip_ready)&&
            view.ip==(phase==LinkPhase::ip_ready)&&
            view.link_token==(phase==LinkPhase::ip_ready?std::optional<std::uint64_t>{1}:std::nullopt)&&
            view.deadline==((phase==LinkPhase::connecting||phase==LinkPhase::associated)?
                std::optional<Tick>{10}:std::nullopt),"direct sequence reference state");
    }
    std::printf("THERMION_NETWORK_MOCK_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
