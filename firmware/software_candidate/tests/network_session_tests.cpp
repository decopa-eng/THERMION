#include "thm/network_session_owner.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* l){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",l);}}
using R=SessionResult;using P=LinkPhase;using L=TransportLane;
template<L lane> void exercise(){
    NetworkStatusOwner wifi(10);NetworkSessionOwner<lane> owner(wifi.port());
    NetworkIdentity id{1,1};SessionToken t{lane,id,1,1};
    constexpr std::array<std::uint8_t,3> data{1,2,3};
    NetworkSessionReader api(SessionConsumer::api,lane,owner.port());
    check(owner.begin(id,1,10,0)==R::refused,"no address");
    check(wifi.submit({id,1,0,P::addressed},0),"address");
    check(owner.begin(id,1,10,0)==R::accepted,"session");
    check(owner.start(t,257,5,0)==R::refused,"capacity");
    check(owner.start(t,3,5,0)==R::accepted,"start");
    check(owner.fragment(t,0,std::span(data).first(1),false,0)==R::accepted,"partial");
    check(!api.read(t,0),"partial not visible");
    check(owner.notify(t,true,0)==R::refused,"no early notification");
    check(owner.fragment(t,1,std::span(data).subspan(1),true,0)==R::complete,"complete");
    auto p=api.read(t,0);check(p&&p->size==3&&p->bytes[0]==1&&p->bytes[2]==3&&p->bytes[3]==0,"copied payload");
    check(!api.read(t,0),"single consumption");
    check(owner.notify(t,false,0)==R::notification_failed,"notification independent");
    check(owner.start(t,3,5,0)==R::refused,"operation replay");
    ++t.operation;check(owner.start(t,3,5,0)==R::accepted,"next operation");
    check(owner.fragment(t,1,data,true,0)==R::retired,"invalid offset retires");
    check(!api.read(t,0),"no malformed payload");
    ++t.operation;check(owner.start(t,3,5,0)==R::accepted&&owner.fragment(t,0,data,true,0)==R::complete,"ready before IP change");
    check(wifi.submit({{1,2},2,1,P::addressed},1),"IP change");
    check(!api.read(t,1)&&owner.notify(t,true,1)==R::refused,"old complete retired");
    id={1,2};check(owner.begin(id,1,10,1)==R::refused,"session replay");
    check(owner.begin(id,2,10,1)==R::accepted,"new IP session");
    t={lane,id,2,1};check(owner.start(t,3,3,1)==R::accepted&&owner.fragment(t,0,data,true,1)==R::complete,"expiring operation");
    check(!api.read(t,3),"exclusive expiry");
    ++t.operation;check(owner.start(t,3,9,3)==R::accepted,"fresh operation");
    check(wifi.submit({{1,0},3,3,P::associated},3),"address loss");
    check(owner.fragment(t,0,data,true,3)==R::refused,"address loss retires");
    check(wifi.submit({{1,3},4,3,P::addressed},3),"new address");
    id={1,3};check(owner.begin(id,3,8,3)==R::accepted,"new address session");
    t={lane,id,3,1};check(owner.start(t,3,8,3)==R::accepted&&owner.fragment(t,0,data,true,3)==R::complete,"new message");
    for(auto role:{SessionConsumer::api,SessionConsumer::bambu,SessionConsumer::klipper,SessionConsumer::snapmaker,SessionConsumer::prusa}){
        NetworkSessionReader reader(role,lane,owner.port());
        if(!supports(role,lane))check(!reader.read(t,3),"unsupported consumer");
    }
    check(api.read(t,3).has_value(),"unsupported reader did not consume");
    check(owner.notify(t,true,3)==R::notified,"notification success");
    for(auto role:{SessionConsumer::api,SessionConsumer::bambu,SessionConsumer::klipper,SessionConsumer::snapmaker,SessionConsumer::prusa}){
        if(!supports(role,lane))continue;
        ++t.operation;
        check(owner.start(t,3,8,3)==R::accepted&&owner.fragment(t,0,data,true,3)==R::complete,"supported consumer fixture");
        NetworkSessionReader reader(role,lane,owner.port());
        auto wrong=t;wrong.lane=lane==L::http?L::mqtt:L::http;
        check(!reader.read(wrong,3),"wrong lane refused");
        auto result=reader.read(t,3);
        check(result&&result->token==t&&result->size==3,"supported consumer receives payload");
        check(owner.notify(t,true,3)==R::notified,"consumer notification retirement");
    }
    ++t.operation;check(owner.start(t,3,8,3)==R::accepted,"invalid final fixture");
    check(owner.fragment(t,0,std::span(data).first(1),true,3)==R::retired,"premature final retires");
    ++t.operation;check(owner.start(t,3,8,3)==R::accepted,"cancel fixture");
    check(owner.cancel(t,3)==R::retired&&!api.read(t,3),"cancel clears staging");
    check(owner.end(id,3,3)==R::retired,"explicit end");
    check(owner.begin(id,4,8,3)==R::accepted,"new session");
    check(owner.begin(id,5,8,8)==R::refused,"expired new lease refused");
    check(owner.begin(id,5,12,8)==R::accepted,"new lease after expiry");
    check(!api.read(t,7)&&owner.begin(id,6,12,9)==R::refused,"clock regression terminal");
}
static_assert(!std::is_copy_constructible_v<HttpSessionOwner>);
}
int main(){exercise<L::http>();exercise<L::mqtt>();exercise<L::websocket>();std::printf("THERMION_SOFTWARE_NETWORK_SESSION %u/%u\n",n-failed,n);return failed?1:0;}
