#include "thm/bambu_report_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <string>
#include <vector>
using namespace thm::candidate;
namespace {
using A=pa::PrinterActivity;using R=SessionResult;
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
std::string body(std::string_view state,std::string_view progress){return "{\"print\":{\"command\":\"push_status\",\"gcode_state\":\""+std::string(state)+"\",\"mc_percent\":"+std::string(progress)+"}}";}
void parse(){
    auto good=R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":42,"chamber_temper":48,"ams":{"ams":[]}}})";
    auto o=decode_bambu_report(good);check(o&&o->activity==A::printing&&o->progress==420,"documented report fields");
    for(std::size_t i=0;i<std::string_view(good).size();++i)check(!decode_bambu_report(std::string_view(good).substr(0,i)),"every truncation");
    for(auto s:{"IDLE","FINISH"}){o=decode_bambu_report(body(s,"100"));check(o&&o->activity==A::idle&&!o->progress,"idle progress unknown");}
    for(auto s:{"PREPARE","SLICING"}){o=decode_bambu_report(body(s,"50"));check(o&&!o->activity&&!o->progress,"preparation unknown");}
    o=decode_bambu_report(body("PAUSE","0"));check(o&&o->activity==A::paused&&o->progress==0,"known zero");
    o=decode_bambu_report(body("FAILED","50"));check(o&&o->activity==A::fault&&!o->progress,"fault");
    o=decode_bambu_report(body("RUNNING","100"));check(o&&o->progress==1000,"maximum");
    o=decode_bambu_report(R"({"print":{"command":"push_status","mc_percent":50}})");check(o&&!o->activity&&!o->progress,"progress alone unknown");
    o=decode_bambu_report(R"({"print":{"command":"push_status","gcode_state":"RUNNING"}})");check(o&&o->activity==A::printing&&!o->progress,"state alone");
    o=decode_bambu_report(R"({"print":{"command":"push_status","extra":[{"x":"}\\\"[,]"},null]}})");check(o&&!o->activity&&!o->progress,"opaque unrelated fields");
    for(auto p:{"-1","-0","101","1.0","1e2","1e999","null","true","\"12\"","65536"})check(!decode_bambu_report(body("RUNNING",p)),"bad integer percent");
    for(auto s:{R"({})",R"({"print":{}})",R"({"print":null})",R"({"print":{"command":"other"}})",R"({"print":{"command":"push_status","gcode_state":"NEW"}})",R"({"print":{"command":"push_status","gcode_state":"RUNNING","gcode_state":"FAILED"}})",R"({"print":{"command":"push_status","\u0067code_state":"RUNNING"}})",R"({"print":{"command":"push_status"},"print":{}})",R"({"print":{"command":"push_status","mc_percent":1,"mc_percent":2}})"})check(!decode_bambu_report(s),"unsupported or ambiguous response");
    check(!decode_bambu_report(std::string(257,' ')),"size cap");
    check(!decode_bambu_report(R"({"print":{"command":"push_status","gcode_state":"RUNNING"},"error":{}})"),"contradictory error envelope");
}
std::vector<std::uint8_t> frame(std::string_view body,std::string_view topic){
    std::vector<std::uint8_t> out{0x30};auto length=body.size()+topic.size()+2;
    if(length>=128){out.push_back(static_cast<std::uint8_t>((length%128)|0x80));out.push_back(static_cast<std::uint8_t>(length/128));}
    else out.push_back(static_cast<std::uint8_t>(length));
    out.push_back(0);out.push_back(static_cast<std::uint8_t>(topic.size()));out.insert(out.end(),topic.begin(),topic.end());out.insert(out.end(),body.begin(),body.end());return out;
}
void integration(){
    NetworkStatusOwner wifi(20);pa::AdvisoryConfig c{{pa::PrinterProvider::bambu,11,22},true,true,false,3,0,0};
    std::string serial="ABC123";BambuReportOwner owner(wifi.port(),c,serial);serial="DIFFERENT";
    ModesAdvisoryReader modes(owner.port());NetworkIdentity id{1,1};SessionToken t{TransportLane::mqtt,id,1,1};pa::PrinterSession identity{c.source,1,1};
    check(!owner.begin(id,1,10,0),"no network");check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,10,0),"begin");
    for(auto bad:{"","a","A/B","+","#","A B"}){BambuReportOwner invalid(wifi.port(),c,bad);check(!invalid.begin(id,1,10,0),"invalid serial");}
    BambuReportOwner max(wifi.port(),c,std::string(32,'A'));check(max.begin(id,1,10,0),"max serial");
    auto max_frame=frame(body("RUNNING","50"),"device/"+std::string(32,'A')+"/report");
    check(max.start(t,max_frame.size(),2,0)==R::accepted&&max.fragment(t,0,max_frame,true,0)==R::complete&&max.ingest(t,0)&&max.notify(t,true,0)==R::notified,"max serial topic exact match");
    BambuReportOwner long_id(wifi.port(),c,std::string(33,'A'));check(!long_id.begin(id,1,10,0),"oversized serial");
    auto send=[&](std::string_view s,NetworkTick now,std::string_view topic="device/ABC123/report"){auto bytes=frame(s,topic);check(bytes.size()<=session_capacity,"bounded frame");check(owner.start(t,bytes.size(),now+2,now)==R::accepted,"start");check(owner.fragment(t,0,bytes,true,now)==R::complete,"complete");return owner.ingest(t,now);};
    check(send(body("RUNNING","50"),0),"actual MQTT ingest");auto first=owner.view(0);check(first.observation.progress_permille&&first.observation.progress_permille->value==500&&first.revisions.activity==1,"typed model");
    check(modes.recheck(first,id,TransportLane::mqtt,identity,0,3).revisions.progress==1,"modes consumer");
    check(!owner.ingest(t,0)&&owner.notify(t,true,0)==R::notified,"one use");++t.operation;
    check(send(R"({"print":{"command":"push_status","gcode_state":"RUNNING"}})",1),"state delta");auto v=owner.view(1);check(v.observation.progress_permille&&!v.observation.progress_permille->value&&v.revisions.progress==2,"old progress cleared");
    check(!modes.recheck(first,id,TransportLane::mqtt,identity,1,3).observation.activity,"old revision denied");check(owner.notify(t,true,1)==R::notified,"retire op");++t.operation;
    check(send(R"({"print":{"command":"push_status","mc_percent":90}})",1)&&owner.notify(t,true,1)==R::notified,"progress delta");v=owner.view(1);check(v.observation.activity&&!v.observation.activity->value&&v.observation.progress_permille&&!v.observation.progress_permille->value,"no cross-report inference");
    check(!owner.view(5).observation.activity,"receipt age");check(wifi.submit({{1,2},2,5,LinkPhase::addressed},5)&&!owner.view(5).network,"IP retirement");
    id={1,2};check(!owner.begin(id,1,10,5)&&owner.begin(id,2,10,5),"fresh session");t={TransportLane::mqtt,id,2,1};
    check(!send(body("RUNNING","50"),5,"device/OTHER/report")&&!owner.view(5).network,"wrong topic retires");check(owner.begin(id,3,10,5),"new session");t.session=3;
    check(send(body("PAUSE","10"),5)&&owner.notify(t,true,5)==R::notified,"fresh response");++t.operation;
    check(owner.start(t,4,8,5)==R::accepted&&!owner.ingest(t,5)&&owner.view(5).observation.activity.has_value(),"incomplete retains bounded prior");
    constexpr std::array<std::uint8_t,4> bad{1,2,3,4};check(owner.fragment(t,0,bad,true,5)==R::complete&&!owner.ingest(t,5)&&!owner.view(5).network,"bad MQTT retires");
    check(owner.begin(id,4,10,5),"new session after invalid frame");t={TransportLane::mqtt,id,4,1};check(!send("{bad",5)&&!owner.view(5).network,"invalid JSON retires");
    check(owner.begin(id,5,10,5)&&!owner.view(4).network&&!owner.begin(id,6,10,6),"clock regression terminal");
}
}
int main(){parse();integration();std::printf("THERMION_SOFTWARE_BAMBU_REPORT %u/%u\n",n-failed,n);return failed?1:0;}
