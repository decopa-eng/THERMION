#include "thm/snapmaker_status_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <string>
using namespace thm::candidate;
namespace {
using A=pa::PrinterActivity;using R=SessionResult;using P=SnapmakerProfile;
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr auto profile=P::legacy_printing_only;
constexpr std::string_view sample=R"({"status":"RUNNING","printStatus":"Printing","progress":0.1236,"fileName":"part.gcode","moduleList":{"enclosure":true}})";
auto decode(std::string_view s){return decode_snapmaker(s,profile);}
void parse(){
    auto o=decode(sample);check(o&&o->activity==A::printing&&o->progress==124,"selected printing profile");
    for(std::size_t i=0;i<sample.size();++i)check(!decode(sample.substr(0,i)),"every truncated report");
    o=decode_snapmaker(sample,P::unconfirmed);check(o&&!o->activity&&!o->progress,"unknown toolhead not printing");
    check(!decode_snapmaker(sample,static_cast<P>(255)),"unknown profile rejected");
    o=decode(R"({"status":"RUNNING","progress":0.5})");check(o&&!o->activity&&!o->progress,"generic run not printing");
    o=decode(R"({"status":"PAUSED","printStatus":"Printing","progress":0})");check(o&&o->activity==A::paused&&o->progress==0,"explicit paused active print zero");
    o=decode(R"({"status":"RUNNING","printStatus":"Printing","progress":1})");check(o&&o->progress==1000,"maximum");
    o=decode(R"({"status":"RUNNING","printStatus":"Printing","progress":null})");check(o&&o->activity==A::printing&&!o->progress,"null progress unknown");
    o=decode(R"({"status":"RUNNING","printStatus":"Printing"})");check(o&&o->activity==A::printing&&!o->progress,"omitted progress unknown");
    o=decode(R"({"status":"IDLE","progress":0.5})");check(o&&o->activity==A::idle&&!o->progress,"idle ignores stale progress");
    o=decode(R"({"status":"IDLE","printStatus":"Idle","progress":1})");check(o&&o->activity==A::idle&&!o->progress,"consistent idle");
    o=decode(R"({"status":"IDLE","printStatus":"Printing"})");check(o&&!o->activity,"contradictory idle unknown");
    o=decode(R"({"status":"RUNNING","printStatus":"Idle"})");check(o&&!o->activity,"contradictory run unknown");
    o=decode(R"({"status":"RUNNING","printStatus":"Laser","progress":1})");check(o&&!o->activity&&!o->progress,"other job unknown");
    o=decode(R"({"status":"FUTURE","printStatus":"Printing","progress":1})");check(o&&!o->activity&&!o->progress,"unrecognized state unknown");
    for(auto v:{"-0","-1","1.001","1e999","true","\"0.2\""})check(!decode("{\"status\":\"RUNNING\",\"printStatus\":\"Printing\",\"progress\":"+std::string(v)+"}"),"invalid fraction");
    for(auto s:{R"({})",R"({"status":null})",R"({"status":"IDLE","status":"RUNNING"})",R"({"status":"IDLE","\u0073tatus":"RUNNING"})",R"({"status":"IDLE","error":{}})",R"({"status":"IDLE","printStatus":true})",R"({"status":"IDLE","progress":0,"progress":null})",R"({"status":"IDLE","x":1,"x":2})",R"({"status":"IDLE","x":[1,]})",R"({"status":"IDLE"} {})"})check(!decode(s),"invalid or ambiguous response");
    check(!decode(std::string(257,' ')),"size cap");
}
void integration(){
    NetworkStatusOwner wifi(20);pa::AdvisoryConfig c{{pa::PrinterProvider::snapmaker,11,22},true,true,false,3,0,0};
    SnapmakerStatusOwner owner(wifi.port(),c,profile);ModesAdvisoryReader modes(owner.port());NetworkIdentity id{1,1};SessionToken t{TransportLane::http,id,1,1};pa::PrinterSession identity{c.source,1,1};
    check(!owner.begin(id,1,10,0),"no network");check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,10,0),"begin");
    auto send=[&](std::string_view s,NetworkTick now){
        auto frame="HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(s.size())+"\r\nContent-Type: application/json\r\n\r\n"+std::string(s);
        auto bytes=std::span(reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size());
        check(frame.size()<=session_capacity,"bounded frame");check(owner.start(t,bytes.size(),now+2,now)==R::accepted,"start");
        check(owner.fragment(t,0,bytes,true,now)==R::complete,"complete");return owner.ingest(t,now);
    };
    check(send(sample,0),"HTTP ingest");auto first=owner.view(0);
    check(first.observation.progress_permille&&first.observation.progress_permille->value==124&&first.revisions.activity==1,"typed model");
    check(modes.recheck(first,id,TransportLane::http,identity,0,3).revisions.progress==1,"modes consumer");
    check(!owner.ingest(t,0)&&owner.notify(t,true,0)==R::notified,"one use");++t.operation;
    check(send(R"({"status":"RUNNING","printStatus":"Printing"})",1),"missing progress");
    auto v=owner.view(1);check(v.observation.progress_permille&&!v.observation.progress_permille->value&&v.revisions.progress==2,"omission clears progress");
    check(!modes.recheck(first,id,TransportLane::http,identity,1,3).observation.activity,"old revision denied");
    check(owner.notify(t,true,1)==R::notified,"notify");++t.operation;
    check(send(R"({"status":"RUNNING","progress":0.5})",1)&&owner.notify(t,true,1)==R::notified,"generic run unknown");
    v=owner.view(1);check(v.observation.activity&&!v.observation.activity->value&&!v.observation.chamber_milli_c,"no chamber inference");
    check(!owner.view(5).observation.activity,"receipt expiry");check(wifi.submit({{1,2},2,5,LinkPhase::addressed},5)&&!owner.view(5).network,"IP retirement");
    id={1,2};check(!owner.begin(id,1,10,5)&&owner.begin(id,2,10,5),"new session");t={TransportLane::http,id,2,1};
    check(!send("{bad",5)&&!owner.view(5).network,"malformed consumed input retires");
    check(owner.begin(id,3,10,5),"fresh session");t.session=3;
    check(send(sample,5)&&owner.notify(t,true,5)==R::notified,"fresh observation");++t.operation;
    check(owner.start(t,4,8,5)==R::accepted&&!owner.ingest(t,5)&&owner.view(5).observation.activity.has_value(),"incomplete retains bounded prior");
    constexpr std::array<std::uint8_t,4> bad{1,2,3,4};check(owner.fragment(t,0,bad,true,5)==R::complete&&!owner.ingest(t,5)&&!owner.view(5).network,"bad HTTP retires");
    check(owner.begin(id,4,10,5)&&!owner.view(4).network&&!owner.begin(id,5,10,6),"clock regression terminal");
    SnapmakerStatusOwner no_profile(wifi.port(),c,static_cast<P>(255));check(!no_profile.begin(id,1,10,5),"invalid profile owner refuses");
}
}
int main(){parse();integration();std::printf("THERMION_SOFTWARE_SNAPMAKER_STATUS %u/%u\n",n-failed,n);return failed?1:0;}
