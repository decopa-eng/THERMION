#include "thm/signed_http_socket_owner.hpp"
#include "thm/api_mode_status_owner.hpp"
#include "thm/api_credential_owner.hpp"
#include "thm/network_status_owner.hpp"
#include "thm/api_wire.hpp"
#include <string_view>
using namespace thm::candidate;
namespace {
using L=TransportLane;using R=SessionResult;using O=ApiOutcome;
constexpr AuthKey key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
constexpr AuthEpoch epoch{1,2,3};
constexpr AuthSignature status_sig{0x70,0x39,0x09,0xa4,0x05,0x60,0xf4,0xdf,0x53,0x75,0xdc,0x89,0xd2,0xdd,0x44,0x6b,0x13,0x89,0x5e,0xbf,0x6a,0xee,0x38,0x62,0xb4,0xad,0x1b,0x3e,0x9d,0x69,0x05,0x11,0x10,0x76,0xe6,0xfc,0xa9,0x6c,0x27,0x7a,0x5c,0xa5,0xf1,0xbf,0x02,0x4d,0x39,0x95,0xb1,0xba,0xff,0x6a,0x76,0x87,0xfa,0xd2,0xda,0x0b,0x08,0x3e,0x85,0xe6,0xa3,0x05};
constexpr AuthSignature stop_sig{0xfe,0x6b,0x1c,0xb8,0xaf,0x46,0xb1,0xf7,0xeb,0x07,0xa5,0x0f,0x1a,0x4b,0x07,0x3f,0xee,0xa1,0x81,0xb1,0x9d,0x36,0xde,0x1e,0x15,0x7b,0x78,0x04,0x68,0x89,0x08,0x14,0x44,0xa2,0x15,0xc0,0x3f,0x16,0xe8,0x81,0xa8,0xe9,0x45,0x01,0x87,0xcf,0xfb,0x52,0x57,0x4e,0x60,0x67,0xb0,0x08,0x63,0x58,0x59,0x86,0x36,0xed,0x55,0xf1,0x1b,0x0b};
constexpr NetworkIdentity id{1,1};
std::optional<SessionPayload> frame(SignedApiProof const& proof) noexcept {
    auto body=encode_web_ui_proof(proof);if(!body)return {};
    constexpr std::string_view header="POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n";
    static_assert(header.size()+api_wire_body_size<=session_capacity);
    SessionPayload p{body->token,0,{}};
    for(char c:header)p.bytes[p.size++]=static_cast<std::uint8_t>(c);
    for(std::size_t i=0;i<body->size;++i)p.bytes[p.size++]=body->bytes[i];
    return p;
}
}
int candidate_signed_fixture() noexcept {
    NetworkStatusOwner wifi(20);HttpSessionOwner session(wifi.port());
    ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    ApiWireInput wire(L::http,session.port());SignedApiIngress api(L::http,wire.port(),wifi.port(),store.port(),status.port(),modes,5);
    SessionToken t{L::http,id,1,1};
    if(!wifi.submit({id,1,0,LinkPhase::addressed},0)||session.begin(id,1,10,0)!=R::accepted||
       !store.install({1,key,epoch,id,L::http,1,10,true,true},0,true))return 1;
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    if(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)!=thm::ModeResult::admitted_mock||
       !status.capture(ev)||modes.view().generation!=3)return 2;
    auto deliver=[&](SignedApiProof const& proof,O expected) noexcept {
        auto p=frame(proof);if(!p||session.start(t,p->size,5,0)!=R::accepted||
            session.fragment(t,0,std::span(p->bytes).first(p->size),true,0)!=R::complete)return false;
        auto reply=api.handle(t,0);
        return reply.outcome==expected&&(reply.status.has_value()==(expected==O::status_available))&&
            api.handle(t,0).outcome==O::refused&&session.notify(t,true,0)==R::notified;
    };
    SignedApiProof p{1,epoch,{t,ApiOperation::status,0,5},status_sig};
    if(!deliver(p,O::status_available))return 3;
    ++t.operation;p.request.token=t;p.request.operation=ApiOperation::stop;p.request.mode_generation=3;
    if(!deliver(p,O::refused)||modes.view().stop_asserted())return 4;
    ++t.operation;p.request.token=t;p.signature=stop_sig;
    if(!deliver(p,O::stop_applied_mock)||!modes.view().stop_asserted())return 5;
    if(!store.revoke(1,true))return 6;
    ++t.operation;p.request.token=t;
    if(!deliver(p,O::refused))return 7;
    // Distinct store for the socket composition. No socket is opened here.
    ApiCredentialOwner other;SignedHttpSocketOwner sock(wifi.port(),other.port(),{},modes,5);
    if(sock.begin(-1,t,5,0)||sock.step(0).progress!=SignedSocketProgress::refused||sock.cancel())return 8;
    return 0;
}
