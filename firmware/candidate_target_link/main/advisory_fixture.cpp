#include "thm/bambu_report_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/snapmaker_status_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <charconv>
using namespace thm::candidate;
namespace {
using R=SessionResult;using L=TransportLane;using P=pa::PrinterProvider;
constexpr NetworkIdentity id{1,1};
constexpr pa::AdvisoryConfig config(P p){return {{p,11,22},true,true,false,3,0,0};}
std::optional<SessionPayload> http(std::string_view body) noexcept {
    SessionPayload p{{L::http,id,1,1},0,{}};
    auto put=[&](std::string_view s){
        if(s.size()>p.bytes.size()-p.size)return false;
        for(char c:s)p.bytes[p.size++]=static_cast<std::uint8_t>(c);
        return true;
    };
    std::array<char,3> digits{};
    auto n=std::to_chars(digits.data(),digits.data()+digits.size(),body.size());
    if(n.ec!=std::errc{}||!put("HTTP/1.1 200 OK\r\nContent-Length: ")||
       !put({digits.data(),static_cast<std::size_t>(n.ptr-digits.data())})||
       !put("\r\nContent-Type: application/json\r\n\r\n")||!put(body))return {};
    return p;
}
std::optional<SessionPayload> mqtt(std::string_view body) noexcept {
    constexpr std::string_view topic="device/ABC123/report";
    auto len=2+topic.size()+body.size();
    if(len>=128||body.empty())return {};
    SessionPayload p{{L::mqtt,id,1,1},0,{}};
    p.bytes[p.size++]=0x30;p.bytes[p.size++]=static_cast<std::uint8_t>(len);
    p.bytes[p.size++]=0;p.bytes[p.size++]=static_cast<std::uint8_t>(topic.size());
    for(char c:topic)p.bytes[p.size++]=static_cast<std::uint8_t>(c);
    for(char c:body)p.bytes[p.size++]=static_cast<std::uint8_t>(c);
    return p;
}
template<class Owner>
bool run(Owner& owner,P provider,std::optional<SessionPayload> const& p,std::uint16_t progress) noexcept{
    if(!p||!owner.begin(id,1,10,0))return false;
    auto t=p->token;
    if(owner.start(t,p->size,2,0)!=R::accepted||
       owner.fragment(t,0,std::span(p->bytes).first(1),false,0)!=R::accepted||
       owner.ingest(t,0)||
       owner.fragment(t,1,std::span(p->bytes).subspan(1,p->size-1),true,0)!=R::complete||
       !owner.ingest(t,0)||owner.ingest(t,0)||owner.notify(t,true,0)!=R::notified)return false;
    auto cached=owner.view(0);
    auto v=ModesAdvisoryReader(owner.port()).recheck(cached,id,t.lane,{config(provider).source,1,1},0,3);
    return v.observation.activity&&v.observation.activity->value==pa::PrinterActivity::printing&&
        v.observation.progress_permille&&v.observation.progress_permille->value==progress&&
        !v.observation.chamber_milli_c&&owner.start(t,p->size,2,0)==R::refused&&
        !owner.view(4).observation.activity;
}
}
int candidate_advisory_fixture() noexcept {
    // Independent owners and local logical time only, no actual network.
    NetworkStatusOwner wifi(20);
    if(!wifi.submit({id,1,0,LinkPhase::addressed},0))return 1;
    {
        BambuReportOwner owner(wifi.port(),config(P::bambu),"ABC123");
        if(!run(owner,P::bambu,mqtt(R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":42}})"),420))return 2;
    }
    // Each provider has its own simulated monotonic clock.
    {
        NetworkStatusOwner n(20);if(!n.submit({id,1,0,LinkPhase::addressed},0))return 3;
        MoonrakerOwner owner(n.port(),config(P::klipper));
        if(!run(owner,P::klipper,http(R"({"result":{"eventtime":1,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.5}}}})"),500))return 4;
    }
    {
        NetworkStatusOwner n(20);if(!n.submit({id,1,0,LinkPhase::addressed},0))return 5;
        PrusaLinkOwner owner(n.port(),config(P::prusa));
        if(!run(owner,P::prusa,http(R"({"printer":{"state":"PRINTING"},"job":{"progress":25}})"),250))return 6;
    }
    {
        NetworkStatusOwner n(20);if(!n.submit({id,1,0,LinkPhase::addressed},0))return 7;
        SnapmakerStatusOwner owner(n.port(),config(P::snapmaker),SnapmakerProfile::legacy_printing_only);
        if(!run(owner,P::snapmaker,http(R"({"status":"RUNNING","printStatus":"Printing","progress":0.25})"),250))return 8;
    }
    SessionPayload ws{{L::websocket,id,1,1},4,{0x81,2,'{','}'}};
    if(!parse_websocket_text(ws))return 9;
    ws.bytes[1]=0x82;if(parse_websocket_text(ws))return 10;
    return 0;
}
