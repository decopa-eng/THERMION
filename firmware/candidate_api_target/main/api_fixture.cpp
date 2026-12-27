#include "thm/api_eof_socket_ingress.hpp"
#include "thm/network_status_owner.hpp"
#include "thm/snapmaker_status_request.hpp"
using namespace thm::candidate;
namespace {
using L=TransportLane;using R=SessionResult;
constexpr NetworkIdentity id{1,1};
constexpr std::string_view header="POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n";
std::optional<SessionPayload> frame(SessionPayload const& body) noexcept {
    SessionPayload p{body.token,0,{}};
    auto append=[&](std::uint8_t x){p.bytes[p.size++]=x;};
    if(body.token.lane==L::http){
        for(char c:header)append(static_cast<std::uint8_t>(c));
    }else if(body.token.lane==L::mqtt){
        constexpr std::string_view topic="thermion/api/v2";
        auto n=body.size+topic.size()+2;
        append(0x30);append(static_cast<std::uint8_t>((n%128)|0x80));append(static_cast<std::uint8_t>(n/128));
        append(0);append(static_cast<std::uint8_t>(topic.size()));
        for(char c:topic)append(static_cast<std::uint8_t>(c));
    }else{
        append(0x82);append(0xfa);append(1);append(2);append(3);append(4);
    }
    for(std::size_t i=0;i<body.size;++i)append(body.token.lane==L::websocket?
        static_cast<std::uint8_t>(body.bytes[i]^p.bytes[2+i%4]):body.bytes[i]);
    return p;
}
template<L lane> bool exercise() noexcept {
    NetworkStatusOwner wifi(20);NetworkSessionOwner<lane> session(wifi.port());
    ApiWireInput wire(lane,session.port());
    SessionToken t{lane,id,1,1};
    // Intentionally invalid all-zero signature. The fixture demonstrates
    // serialization and framing only, NOT authentication or authorization.
    SignedApiProof proof{1,{1},{t,ApiOperation::status,0,5},{}};
    auto body=encode_web_ui_proof(proof);if(!body)return false;
    auto p=frame(*body);
    if(!p||!wifi.submit({id,1,0,LinkPhase::addressed},0)||session.begin(id,1,10,0)!=R::accepted||
       session.start(t,p->size,5,0)!=R::accepted||
       session.fragment(t,0,std::span(p->bytes).first(1),false,0)!=R::accepted||wire.read(t,0)||
       session.fragment(t,1,std::span(p->bytes).subspan(1,p->size-1),true,0)!=R::complete)return false;
    auto raw=wire.read(t,0);
    if(!raw||raw->size!=body->size||raw->bytes!=body->bytes||wire.read(t,0)||
       session.notify(t,true,0)!=R::notified||session.start(t,p->size,5,0)!=R::refused)return false;
    ++t.operation;p->token=t;p->bytes[0]=0;
    return session.start(t,p->size,5,0)==R::accepted&&
        session.fragment(t,0,std::span(p->bytes).first(p->size),true,0)==R::complete&&
        !wire.read(t,0)&&session.notify(t,false,0)==R::notification_failed;
}
}
int candidate_api_fixture() noexcept {
    if(!exercise<L::http>())return 1;
    if(!exercise<L::mqtt>())return 2;
    if(!exercise<L::websocket>())return 3;
    constexpr auto profile=SnapmakerProfile::legacy_printing_only;
    constexpr std::string_view token="01234567-89ab-cdef-0123-456789abcdef"; // synthetic only
    auto request=make_snapmaker_status_request(profile,token);
    if(!request||request->target()!="/api/v1/status?token=01234567-89ab-cdef-0123-456789abcdef"||
       request->port!=8080||make_snapmaker_status_request(profile,"x&command=bad")||
       make_snapmaker_status_request(SnapmakerProfile::unconfirmed,token))return 4;
    NetworkStatusOwner wifi(20);
    if(!wifi.submit({id,1,0,LinkPhase::addressed},0))return 5;
    ApiEofSocketIngress unavailable(wifi.port(),-1,{L::http,id,1,1},5);
    if(unavailable.step(0)!=ApiSocketProgress::retired||unavailable.take_unverified(0))return 6;
    return 0;
}
