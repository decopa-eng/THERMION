#include "thm/prusalink_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <string>
using namespace thm::candidate;
namespace {
using A=pa::PrinterActivity;using R=SessionResult;
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
std::string body(std::string_view state,std::string_view progress){return "{\"printer\":{\"state\":\""+std::string(state)+"\"},\"job\":{\"progress\":"+std::string(progress)+"}}";}
void parse(){
    auto good=R"({"job":{"id":42,"progress":42.56},"printer":{"temp_nozzle":214.9,"state":"PRINTING","status_printer":{"ok":true}},"storage":{"name":"LOCAL"}})";
    auto o=decode_prusalink(good);check(o&&o->activity==A::printing&&o->progress==426,"documented telemetry");
    for(std::size_t i=0;i<std::string_view(good).size();++i)check(!decode_prusalink(std::string_view(good).substr(0,i)),"every truncation");
    for(auto s:{"IDLE","READY","FINISHED","STOPPED"}){o=decode_prusalink(body(s,"100"));check(o&&o->activity==A::idle&&!o->progress,"idle without progress");}
    for(auto s:{"BUSY","ATTENTION"}){o=decode_prusalink(body(s,"50"));check(o&&!o->activity&&!o->progress,"ambiguous state unknown");}
    o=decode_prusalink(body("ERROR","50"));check(o&&o->activity==A::fault&&!o->progress,"fault");
    o=decode_prusalink(body("PAUSED","0"));check(o&&o->activity==A::paused&&o->progress==0,"known zero");
    o=decode_prusalink(body("PRINTING","1e2"));check(o&&o->progress==1000,"maximum");
    o=decode_prusalink(R"({"printer":{"state":"PRINTING"}})");check(o&&o->activity==A::printing&&!o->progress,"missing job unknown");
    o=decode_prusalink(R"({"printer":{"state":"PRINTING","status_printer":{"ok":false}},"job":{"progress":50}})");check(o&&!o->activity&&!o->progress,"unhealthy printer");
    o=decode_prusalink(R"({"printer":{"state":"PRINTING","status_printer":{}},"job":{"progress":50}})");check(o&&!o->activity&&!o->progress,"missing health unknown");
    o=decode_prusalink(R"({"printer":{"state":"PRINTING","extra":[{"x":"}\\\"[,]"},null]},"job":{"progress":50}})");check(o&&o->progress==500,"opaque nested fields");
    for(auto p:{"-1","-0","100.001","1e999","null","true","\"12\""})check(!decode_prusalink(body("PRINTING",p)),"bad percent");
    for(auto s:{R"({})",R"({"printer":{}})",R"({"printer":null})",R"({"printer":{"state":"NEW"}})",R"({"printer":{"state":"PRINTING","state":"ERROR"}})",R"({"printer":{"state":"PRINTING","\u0073tate":"ERROR"}})",R"({"printer":{"state":"PRINTING"},"printer":{}})",R"({"printer":{"state":"PRINTING"},"job":{"progress":1,"progress":2}})",R"({"printer":{"state":"PRINTING"},"job":null})",R"({"printer":{"state":"PRINTING"},"error":{}})",R"({"printer":{"state":"PRINTING","status_printer":{"ok":"true"}}})",R"({"printer":{"state":"PRINTING","status_printer":{"ok":true,"ok":false}}})"})check(!decode_prusalink(s),"invalid or ambiguous response");
    check(!decode_prusalink(std::string(257,' ')),"size cap");
}
void integration(){
    NetworkStatusOwner wifi(20);pa::AdvisoryConfig c{{pa::PrinterProvider::prusa,11,22},true,true,false,3,0,0};
    PrusaLinkOwner owner(wifi.port(),c);ModesAdvisoryReader modes(owner.port());NetworkIdentity id{1,1};SessionToken t{TransportLane::http,id,1,1};pa::PrinterSession identity{c.source,1,1};
    check(!owner.begin(id,1,10,0),"no network");check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,10,0),"begin");
    auto send=[&](std::string_view s,NetworkTick now){auto frame="HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(s.size())+"\r\nContent-Type: application/json\r\n\r\n"+std::string(s);auto bytes=std::span(reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size());check(frame.size()<=session_capacity,"bounded frame");check(owner.start(t,bytes.size(),now+2,now)==R::accepted,"start");check(owner.fragment(t,0,bytes,true,now)==R::complete,"complete");return owner.ingest(t,now);};
    check(send(body("PRINTING","50"),0),"HTTP ingest");auto first=owner.view(0);check(first.observation.progress_permille&&first.observation.progress_permille->value==500&&first.revisions.activity==1,"typed model");
    check(modes.recheck(first,id,TransportLane::http,identity,0,3).revisions.progress==1,"modes consumer");
    check(!owner.ingest(t,0)&&owner.notify(t,true,0)==R::notified,"one use");++t.operation;
    check(send(R"({"printer":{"state":"PRINTING"}})",1),"missing job");auto v=owner.view(1);check(v.observation.progress_permille&&!v.observation.progress_permille->value&&v.revisions.progress==2,"omission clears old progress");
    check(!modes.recheck(first,id,TransportLane::http,identity,1,3).observation.activity,"old revision denied");check(owner.notify(t,true,1)==R::notified,"retire op");++t.operation;
    check(send(body("BUSY","50"),1)&&owner.notify(t,true,1)==R::notified,"unknown activity");v=owner.view(1);check(v.observation.activity&&!v.observation.activity->value&&!v.observation.chamber_milli_c,"no chamber inference");
    check(!owner.view(5).observation.activity,"receipt age");check(wifi.submit({{1,2},2,5,LinkPhase::addressed},5)&&!owner.view(5).network,"IP retirement");
    id={1,2};check(!owner.begin(id,1,10,5)&&owner.begin(id,2,10,5),"fresh session");t={TransportLane::http,id,2,1};
    check(!send("{bad",5)&&!owner.view(5).network,"malformed JSON retires");check(owner.begin(id,3,10,5),"new session");t.session=3;
    check(send(body("PAUSED","10"),5)&&owner.notify(t,true,5)==R::notified,"fresh response");++t.operation;
    check(owner.start(t,4,8,5)==R::accepted&&!owner.ingest(t,5)&&owner.view(5).observation.activity.has_value(),"incomplete retains bounded prior");
    constexpr std::array<std::uint8_t,4> bad{1,2,3,4};check(owner.fragment(t,0,bad,true,5)==R::complete&&!owner.ingest(t,5)&&!owner.view(5).network,"bad HTTP retires");
    check(owner.begin(id,4,10,5)&&!owner.view(4).network&&!owner.begin(id,5,10,6),"clock regression terminal");
}
}
int main(){parse();integration();std::printf("THERMION_SOFTWARE_PRUSALINK %u/%u\n",n-failed,n);return failed?1:0;}
