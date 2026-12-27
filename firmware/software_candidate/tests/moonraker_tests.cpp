#include "thm/moonraker_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <string>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using A=pa::PrinterActivity;using R=SessionResult;
std::string body(std::string_view time,std::string_view ready,std::string_view state,std::string_view progress){
    return "{\"result\":{\"eventtime\":"+std::string(time)+",\"status\":{\"webhooks\":{\"state\":\""+std::string(ready)+"\"},\"print_stats\":{\"state\":\""+std::string(state)+"\"},\"virtual_sdcard\":{\"progress\":"+std::string(progress)+"}}}}";
}
void parse(){
    auto good=body("578243.57824499","ready","printing","0.1236");auto o=decode_moonraker(good);
    check(o&&o->activity==A::printing&&o->progress==124,"documented shape and rounding");
    for(std::size_t i=0;i<good.size();++i)check(!decode_moonraker(std::string_view(good).substr(0,i)),"every truncation");
    for(auto s:{"standby","complete","cancelled"}){o=decode_moonraker(body("1","ready",s,"1"));check(o&&o->activity==A::idle&&!o->progress,"terminal job progress unknown");}
    o=decode_moonraker(body("1","ready","paused","0"));check(o&&o->activity==A::paused&&o->progress==0,"known zero");
    o=decode_moonraker(body("1","ready","error","0.2"));check(o&&o->activity==A::fault&&!o->progress,"print fault");
    for(auto s:{"startup","shutdown","error"}){o=decode_moonraker(body("1",s,"printing","0.5"));check(o&&!o->activity&&!o->progress,"not ready hides historic print");}
    for(auto s:{"-0","-1","1.001","1e999","null","true","\"0.1\""})check(!decode_moonraker(body("1","ready","printing",s)),"bad progress");
    for(auto s:{"-1","-0","1e999","null","true"})check(!decode_moonraker(body(s,"ready","printing","0")),"bad eventtime");
    check(!decode_moonraker(body("1","other","printing","0")),"unknown ready state");
    check(!decode_moonraker(body("1","ready","other","0")),"unknown job state");
    o=decode_moonraker(R"({"result":{"status":{},"eventtime":2}})");check(o&&!o->activity&&!o->progress,"empty status unknown");
    o=decode_moonraker(R"({"result":{"eventtime":2,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"}}}})");check(o&&o->activity==A::printing&&!o->progress,"omitted progress unknown");
    for(auto s:{R"({"error":{"code":400}})",R"({"result":{"eventtime":1,"eventtime":2,"status":{}}})",R"({"result":{"eventtime":1,"status":{"webhooks":{"state":"ready","state":"error"}}}})",R"({"result":{"eventtime":1,"status":{"webhooks":{},"webhooks":{}}}})",R"({"result":{"eventtime":1,"status":{"extra":{}}}})",R"({"result":{"eventtime":1,"status":{}},"error":{}})",R"({"result":{"eventtime":1,"status":{},"\u0073tatus":{}}})",R"({"result":{"status":{}}})"})check(!decode_moonraker(s),"ambiguous or invalid envelope");
    check(!decode_moonraker(std::string(257,' ')),"size cap");
}
void integration(){
    NetworkStatusOwner wifi(20);pa::AdvisoryConfig config{{pa::PrinterProvider::klipper,11,22},true,true,false,3,0,0};
    MoonrakerOwner owner(wifi.port(),config);ModesAdvisoryReader modes(owner.port());NetworkIdentity id{1,1};SessionToken t{TransportLane::http,id,1,1};pa::PrinterSession identity{config.source,1,1};
    check(!owner.begin(id,1,10,0),"missing network");check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,10,0),"live session");
    auto send=[&](std::string_view s,NetworkTick now){auto frame="HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(s.size())+"\r\nContent-Type: application/json\r\n\r\n"+std::string(s);auto bytes=std::span(reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size());check(frame.size()<=session_capacity,"bounded frame");check(owner.start(t,bytes.size(),now+2,now)==R::accepted,"start");check(owner.fragment(t,0,bytes,true,now)==R::complete,"complete");return owner.ingest(t,now);};
    check(send(body("100.1","ready","printing","0.5"),0),"actual HTTP reader");auto first=owner.view(0);check(first.observation.progress_permille&&first.observation.progress_permille->value==500&&first.revisions.activity==1,"model projection");
    check(!owner.ingest(t,0)&&owner.notify(t,true,0)==R::notified,"one use");++t.operation;
    check(send(R"({"result":{"eventtime":100.2,"status":{}}})",1),"missing values accepted unknown");auto unknown=owner.view(1);check(unknown.observation.activity&&!unknown.observation.activity->value&&unknown.observation.progress_permille&&!unknown.observation.progress_permille->value&&unknown.revisions.activity==2,"omission clears old values");
    check(!modes.recheck(first,id,TransportLane::http,identity,1,3).observation.activity,"old revision denied");check(owner.notify(t,true,1)==R::notified,"retire op");++t.operation;
    check(!send(body("100.2","ready","printing","0.9"),1)&&!owner.view(1).network,"equal remote eventtime retires");
    check(!owner.begin(id,1,10,1)&&owner.begin(id,2,10,1),"explicit new session");t.session=2;t.operation=1;
    check(send(body("1","ready","printing","1e-1"),1)&&owner.notify(t,true,1)==R::notified,"new remote epoch only new session");
    check(!owner.view(5).observation.activity,"local receipt age");check(wifi.submit({{1,2},2,5,LinkPhase::addressed},5)&&!owner.view(5).network,"address replacement");
    id={1,2};check(owner.begin(id,3,10,5),"new address");t={TransportLane::http,id,3,1};check(!send("{bad",5)&&!owner.view(5).network,"malformed JSON retires");
    check(owner.begin(id,4,10,5),"fresh session after malformed response");t={TransportLane::http,id,4,1};
    check(send(body("2","ready","printing","0.1"),5)&&owner.notify(t,true,5)==R::notified,"fresh value");++t.operation;
    check(owner.start(t,4,8,5)==R::accepted&&!owner.ingest(t,5)&&owner.view(5).observation.activity.has_value(),"incomplete does not retire");
    constexpr std::array<std::uint8_t,4> bad{1,2,3,4};
    check(owner.fragment(t,0,bad,true,5)==R::complete&&!owner.ingest(t,5)&&!owner.view(5).network,"malformed complete HTTP retires");
    check(owner.begin(id,5,10,5),"new session after framing failure");t={TransportLane::http,id,5,1};
    check(send(body("2","ready","printing","0.1"),5)&&owner.notify(t,true,5)==R::notified,"remote clock fixture");++t.operation;
    check(!send(body("1","ready","printing","0.1"),5)&&!owner.view(5).network,"remote clock regression retires");
    check(owner.begin(id,6,10,5)&&!owner.view(4).network&&!owner.begin(id,7,10,6),"clock regression terminal");
}
}
int main(){parse();integration();std::printf("THERMION_SOFTWARE_MOONRAKER %u/%u\n",n-failed,n);return failed?1:0;}
