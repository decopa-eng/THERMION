#include "signed_http_exchange.hpp"
#include "owned_loopback_exchange.hpp"
#include "loopback_listener.hpp"
#include "unverified_http_reply.hpp"
#include "signed_reply_verifier.hpp"
#include "signed_reply_server.hpp"
#include "challenge_client.hpp"
#include "challenge_tcp.hpp"
#include "challenge_listener.hpp"
#include "platform_entropy.hpp"
#include "peer_provision.hpp"
#include "blob_checkpoint.hpp"
#include "thm/network_status_owner.hpp"
#include "thm/api_credential_owner.hpp"
#include <cstdlib>
int candidate_signed_fixture() noexcept;
int exchange_fixture() noexcept {
    using namespace thm::candidate;
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);
    thm::qualification::SignedHttpExchange exchange(wifi.port(),store.port(),{},modes,5);
    if(exchange.begin(-1,{TransportLane::http,{1,1},1,1},5,0)||
       exchange.step(0)!=thm::qualification::ExchangeProgress::closed_without_reply||exchange.cancel())return 1;
    thm::qualification::OwnedLoopbackExchange owned(wifi.port(),store.port(),{},modes,5);
    if(owned.begin(thm::qualification::OwnedStream{}, {TransportLane::http,{1,1},1,1},5,0)||
       owned.step(0)!=thm::qualification::ExchangeProgress::closed_without_reply||owned.cancel())return 2;
    thm::qualification::LoopbackListener listener(wifi.port(),store.port(),{},modes,5);
    // No addressed identity: refuses before creating any socket.
    if(listener.open(5,0)||listener.port()||
       listener.accept_once({TransportLane::http,{1,1},1,1},5,0)!=thm::qualification::LocalAccept::retired)return 3;
    listener.stop();
    if(thm::qualification::decode_unverified_http_reply({},ApiOperation::status,true))return 4;
    thm::qualification::SignedReplyVerifier verifier({}, {}, {},5,0);
    if(verifier.finish({}, {},true,0))return 5;
    thm::qualification::SignedReplyServer server(wifi.port(),store.port(),{},modes,5,{});
    if(server.public_key()||server.handle({}, {},0))return 6;
    if(server.handle_wire({}, {},true,0)||thm::qualification::decode_challenge_request({}, {},true)||
       thm::qualification::finish_challenge_reply(verifier,{},true,0))return 7;
    thm::qualification::ChallengeClient client(store.port(),{}, {},{});
    if(client.begin({},5,0)||client.finish({},true,0)||client.cancel(0))return 8;
    thm::qualification::ChallengeTcp client_tcp(client),server_tcp(server);
    if(client_tcp.begin_client(thm::qualification::OwnedStream{}, {},5,0)||server_tcp.begin_server(thm::qualification::OwnedStream{}, {},5,0)||
       client_tcp.step(0).claim||server_tcp.step(0).claim)return 9;
    client_tcp.cancel(0);server_tcp.cancel(0);
    thm::qualification::ChallengeListener challenge_listener(wifi.port(),store.port(),{},modes,5,{});
    if(challenge_listener.open(5,0)||challenge_listener.port()||
       challenge_listener.accept_once({},5,0)!=thm::qualification::ChallengeAccept::retired||
       challenge_listener.step(0).claim)return 10;
    challenge_listener.stop();
#ifdef ESP_PLATFORM
    // Link fixture intentionally never grants a physical entropy lease.
    thm::qualification::PlatformEntropy entropy;
    auto entropy_port=entropy.port();thm::qualification::ChallengeEntropy sample{};
    if(entropy_port.fill(entropy_port.context,sample))return 11;
#endif
    thm::qualification::PeerProvisionOwner provisioning({},{});
    if(provisioning.install({}, {},0,0,true)||provisioning.revoke(0,0,true)||provisioning.port().current())return 12;
    thm::qualification::SignedReplyServer provisioned_server(wifi.port(),provisioning,{},modes,5,{});
    thm::qualification::ChallengeClient provisioned_client(provisioning,{},{});
    thm::qualification::ChallengeListener provisioned_listener(wifi.port(),provisioning,{},modes,5,{});
    if(provisioned_server.public_key()||provisioned_client.begin({},5,0)||
       provisioned_listener.open(5,0)||provisioned_listener.port())return 13;
#ifdef ESP_PLATFORM
    // Invalid handle only: no flash reads, writes, initialization or erasure.
    thm::qualification::NvsCheckpoint nvs(0);
    auto checkpoint=nvs.test_port();
    if(checkpoint.load(checkpoint.context))return 14;
#endif
    thm::qualification::AnchoredCheckpoint anchored({},{});
    auto anchor_port=anchored.port();
    if(anchor_port.load(anchor_port.context)||anchor_port.replace(anchor_port.context,{},{}))return 15;
    return candidate_signed_fixture();
}
#ifdef ESP_PLATFORM
extern "C" void app_main(){if(exchange_fixture()!=0)std::abort();}
#endif
