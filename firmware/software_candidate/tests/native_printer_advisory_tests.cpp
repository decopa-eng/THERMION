#include "thm/native_printer_advisory.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <string>
#include <vector>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using P=pa::PrinterProvider;using L=TransportLane;using R=SessionResult;using I=AdvisoryIngest;
std::string_view name(P p){switch(p){case P::bambu:return "bambu";case P::klipper:return "klipper";case P::snapmaker:return "snapmaker";case P::prusa:return "prusa";}return {};}
std::string json(P p,SessionToken t,std::string_view fields){
    return "{\"provider\":\""+std::string(name(p))+"\",\"model\":11,\"firmware\":22,\"link\":"+std::to_string(t.network.link)+",\"session\":"+std::to_string(t.session)+",\"sequence\":"+std::to_string(t.operation)+","+std::string(fields)+"}";
}
std::vector<std::uint8_t> envelope(L lane,std::string_view body){
    std::vector<std::uint8_t> out;
    if(lane==L::http){auto h="HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(body.size())+"\r\nContent-Type: application/json\r\n\r\n";out.assign(h.begin(),h.end());}
    else if(lane==L::mqtt){constexpr std::string_view topic="thermion/advisory";auto size=body.size()+topic.size()+2;out.push_back(0x30);if(size>=128){out.push_back(static_cast<std::uint8_t>((size%128)|0x80));out.push_back(static_cast<std::uint8_t>(size/128));}else out.push_back(static_cast<std::uint8_t>(size));out.push_back(0);out.push_back(static_cast<std::uint8_t>(topic.size()));out.insert(out.end(),topic.begin(),topic.end());}
    else{out.push_back(0x81);if(body.size()>=126){out.push_back(126);out.push_back(static_cast<std::uint8_t>(body.size()/256));out.push_back(static_cast<std::uint8_t>(body.size()%256));}else out.push_back(static_cast<std::uint8_t>(body.size()));}
    out.insert(out.end(),body.begin(),body.end());return out;
}
template<P provider,L lane> void exercise(){
    NetworkStatusOwner wifi(30);pa::AdvisoryConfig config{{provider,11,22},true,true,true,5,-10000,100000};
    NativePrinterAdvisory<provider,lane> owner(wifi.port(),config);ModesAdvisoryReader modes(owner.port());
    NetworkIdentity id{1,1};SessionToken t{lane,id,1,1};pa::PrinterSession expected{config.source,1,1};
    auto send=[&](std::string_view body,NetworkTick now,I result){auto bytes=envelope(lane,body);check(bytes.size()<=session_capacity,"envelope bound");if(bytes.size()>session_capacity)return;
        check(owner.start(t,bytes.size(),now+2,now)==R::accepted,"start");check(owner.fragment(t,0,bytes,true,now)==R::complete,"complete");
        check(owner.ingest(t,now)==result,"semantic result");check(owner.ingest(t,now)==I::refused,"single consumption");check(owner.notify(t,false,now)==R::notification_failed,"notification separate");++t.operation;};
    check(!owner.begin(id,1,20,0),"missing network");check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,20,0),"begin");
    send(json(provider,t,R"("activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":0})"),0,I::accepted);
    auto original=owner.view(0);check(original.observation.activity&&original.revisions.activity==1&&original.observation.progress_permille&&original.observation.progress_permille->value==0,"known zero");
    check(modes.recheck(original,id,lane,expected,0,5).revisions.activity==1,"actual modes consumer");
    auto other_lane=lane==L::http?L::mqtt:L::http;
    auto copied=original;copied.lane=other_lane;
    check(!modes.recheck(copied,id,lane,expected,0,5).network,"different cached lane");
    check(!modes.recheck(copied,id,other_lane,expected,0,5).network,"different expected live lane");
    send(json(provider,t,R"("activity":{"at":0,"value":"paused"})"),0,I::accepted);
    send(json(provider,t,R"("activity":{"at":0,"value":"printing"})"),0,I::accepted);
    auto v=modes.recheck(original,id,lane,expected,0,5);check(!v.observation.activity&&v.revisions.progress==1,"ABA and omission");
    send(json(provider,t,R"("chamber_milli_c":{"at":0,"value":null})"),0,I::accepted);
    v=owner.view(0);check(v.observation.chamber_milli_c&&!v.observation.chamber_milli_c->value&&v.revisions.chamber==4,"explicit unknown");
    send(json(provider,t,R"("activity":{"at":0,"value":"idle"},"progress_permille":{"at":0,"value":1001})"),0,I::refused);
    send(json(provider,t,R"("chamber_milli_c":{"at":0,"value":100001})"),0,I::refused);
    send(json(provider,t,R"("activity":{"at":1,"value":"idle"})"),0,I::refused);
    auto wrong=provider==P::bambu?P::klipper:P::bambu;send(json(wrong,t,R"("activity":{"at":0,"value":"idle"})"),0,I::refused);
    auto wrongseq=t;++wrongseq.operation;send(json(provider,wrongseq,R"("activity":{"at":0,"value":"idle"})"),0,I::refused);
    send("{bad",0,I::refused);
    v=owner.view(0);check(v.revisions.activity==3&&v.revisions.progress==1&&v.revisions.chamber==4,"rejected no mutation");
    send(json(provider,t,R"("activity":{"at":2,"value":"idle"})"),2,I::accepted);
    auto fresh=owner.view(2);v=modes.recheck(fresh,id,lane,expected,3,1);check(v.observation.activity&&!v.observation.progress_permille&&!v.observation.chamber_milli_c,"stricter field age");
    v=owner.view(6);check(v.observation.activity&&!v.observation.progress_permille&&!v.revisions.chamber,"owner expiry");
    auto old=t;auto bytes=envelope(lane,json(provider,t,R"("activity":{"at":6,"value":"printing"})"));
    check(owner.start(t,bytes.size(),8,6)==R::accepted&&owner.fragment(t,0,bytes,true,6)==R::complete,"pending before IP change");
    check(wifi.submit({{1,2},2,6,LinkPhase::addressed},6),"IP change");
    check(!owner.view(6).network&&owner.ingest(old,6)==I::refused&&!modes.recheck(fresh,id,lane,expected,6,5).network,"old identity retired");
    id={1,2};check(!owner.begin(id,1,10,6)&&owner.begin(id,2,10,6),"fresh session required");
    t={lane,id,2,1};send(json(provider,t,R"("activity":{"at":6,"value":"printing"})"),6,I::accepted);
    check(owner.view(6).revisions.activity==1&&!owner.view(6).observation.progress_permille,"new session empty fields");
    check(!owner.view(10).network,"session lease expiry");check(owner.begin(id,3,20,10),"new lease");
    check(!owner.view(9).network&&!owner.begin(id,4,20,11),"clock terminal");
    NetworkStatusOwner other(10);NetworkIdentity next{1,1};
    check(other.submit({next,1,0,LinkPhase::addressed},0),"second owner network");
    auto limited=config;limited.progress_supported=false;
    NativePrinterAdvisory<provider,lane> narrow(other.port(),limited);
    check(narrow.begin(next,1,10,0),"limited capabilities");
    SessionToken nt{lane,next,1,1};
    auto unsupported=envelope(lane,json(provider,nt,R"("activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":1})"));
    check(narrow.start(nt,unsupported.size(),5,0)==R::accepted&&narrow.fragment(nt,0,unsupported,true,0)==R::complete,"unsupported field fixture");
    check(narrow.ingest(nt,0)==I::refused&&!narrow.view(0).observation.activity,"unsupported field atomic rejection");
    auto mismatch=config;mismatch.source.provider=wrong;
    NativePrinterAdvisory<provider,lane> invalid(other.port(),mismatch);
    check(!invalid.begin(next,1,10,0),"provider configuration mismatch");
    check(!narrow.view({}).network&&!narrow.begin(next,2,10,1),"missing clock terminal");
}
}
int main(){exercise<P::bambu,L::http>();exercise<P::bambu,L::mqtt>();exercise<P::klipper,L::http>();exercise<P::klipper,L::websocket>();exercise<P::snapmaker,L::http>();exercise<P::snapmaker,L::websocket>();exercise<P::prusa,L::http>();std::printf("THERMION_SOFTWARE_NATIVE_ADVISORY %u/%u\n",n-failed,n);return failed?1:0;}
