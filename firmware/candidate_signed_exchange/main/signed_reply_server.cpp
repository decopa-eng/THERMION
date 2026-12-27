#include "signed_reply_server.hpp"
#include "thm/api_wire.hpp"
#include <sodium.h>
#include <utility>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
SessionReadPort SignedReplyServer::input() noexcept {
    return {this,[](void* p,SessionToken token,std::optional<NetworkTick> now) noexcept -> std::optional<SessionPayload>{
        auto& s=*static_cast<SignedReplyServer*>(p);
        if(!s.busy_||!s.staged_||s.staged_->request.token!=token||s.last_now_!=now)return {};
        const auto* proof=std::exchange(s.staged_,nullptr);
        // Consume the view before encoding. All output is independently
        // owned and no provider callbacks occur inside the encoder.
        std::optional<SessionPayload> payload(std::in_place);
        payload->token=token;
        payload->size=api_wire_body_size;
        if(!write_web_ui_proof(std::span(payload->bytes).first(api_wire_body_size),*proof))return {};
        return payload;
    }};
}
CredentialPort SignedReplyServer::scoped_credentials() const noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& s=*static_cast<SignedReplyServer const*>(p);
        auto current=s.credentials_.current();
        return s.busy_&&s.ready_&&!s.retired_&&s.bound_&&current==s.bound_&&s.dispatch_current()?current:std::nullopt;
    }};
}
SignedReplyServer::SignedReplyServer(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl,AuthKey seed) noexcept:
    network_(n),credentials_(c),bound_(c.current()),ingress_(TransportLane::http,input(),n,scoped_credentials(),s,m,ttl){
    static_assert(crypto_sign_SECRETKEYBYTES==64&&crypto_sign_SEEDBYTES==32&&crypto_sign_PUBLICKEYBYTES==32);
    // The value parameter was captured before any credential callback.
    const bool derived=bound_&&bound_->lane==TransportLane::http&&bound_->generation&&
       nonzero_auth_bytes(seed)&&sodium_init()>=0&&
       crypto_sign_seed_keypair(public_.data(),secret_.data(),seed.data())==0&&
       public_!=bound_->key&&crypto_core_ed25519_is_valid_point(public_.data())==1;
    sodium_memzero(seed.data(),seed.size());
    if(!derived){retire();return;}
    ready_=true;
}
SignedReplyServer::SignedReplyServer(NetworkStatusPort n,PeerProvisionOwner& owner,ApiStatusPort s,
    thm::MockModes& m,NetworkTick ttl,AuthKey seed) noexcept:
    SignedReplyServer(n,owner.checked_port(),s,m,ttl,seed){
    provision_=&owner;
    sodium_memzero(seed.data(),seed.size());
    if(!bound_||!owner.matches_pair(*bound_,public_))retire();
}
void SignedReplyServer::retire() noexcept {
    ready_=false;retired_=true;staged_=nullptr;accepted_operation_=0;reserved_intent_={};bound_.reset();
    sodium_memzero(secret_.data(),secret_.size());
}
SignedReplyServer::~SignedReplyServer(){retire();}
std::optional<AuthKey> SignedReplyServer::public_key() const noexcept {
    return ready_&&!retired_?std::optional<AuthKey>{public_}:std::nullopt;
}
bool SignedReplyServer::dispatch_current() const noexcept {
    // Called after the live credential callback. That callback or a
    // preceding network/status callback may have driven another peer
    // sharing this authority. Never authorize an already superseded grant.
    return !provision_||(bound_&&provision_->accepted_operation_current(*bound_,operation_));
}
bool SignedReplyServer::observe_authority(std::optional<NetworkTick> now) noexcept {
    // Observe network callbacks before the final checked credential read.
    // Never cache authority across provider callbacks or public operations.
    const bool clock_ok=now&&(!last_now_||*now>=*last_now_);
    const bool network_ok=clock_ok&&bound_&&*now<bound_->expiry&&
        addressed_identity(network_.current(now),now)==bound_->network;
    auto current=provision_?provision_->checked_at(now):credentials_.current();
    if(!network_ok||!bound_||current!=bound_){retire();return false;}
    last_now_=now;return true;
}
bool SignedReplyServer::tick(std::optional<NetworkTick> now) noexcept {
    if(busy_||!ready_||retired_)return false;
    Busy busy(busy_);
    return observe_authority(now);
}
std::optional<ChallengeReplyBytes> SignedReplyServer::handle_wire(SessionToken token,
    std::span<std::uint8_t const> bytes,bool eof,std::optional<NetworkTick> now) noexcept {
    if(busy_||!ready_||retired_)return {};
    // Snapshot before invoking any provider. Observe clock and authority even
    // for malformed frames; reentrant callbacks cannot dispatch another request.
    auto request=decode_challenge_request(token,bytes,eof);
    if(!tick(now)||!request)return {};
    // A captured frame from another credential generation/epoch must not
    // consume this signer's current-generation operation watermark, even
    // when the authority deliberately retains the same keys and session.
    if(request->proof.generation!=bound_->generation||request->proof.epoch!=bound_->epoch)return {};
    // The private snapshot handler rechecks live authority before dispatch.
    {
        auto auth=challenge_auth(public_,request->proof,request->challenge);
        if(crypto_core_ed25519_is_valid_point(bound_->key.data())!=1||
           crypto_core_ed25519_is_valid_point(request->binding.data())!=1||
           crypto_sign_verify_detached(request->binding.data(),auth.data(),
               static_cast<unsigned long long>(auth.size()),bound_->key.data())!=0)return {};
    }
    auto reply=handle_snapshot(request->proof,request->challenge,now);
    if(!reply)return {};
    return encode_challenge_reply(std::span(reply->response.bytes).first(reply->response.size),reply->signature);
}
std::optional<DetachedServerReply> SignedReplyServer::handle(SignedApiProof proof,
    ReplyChallenge nonce,std::optional<NetworkTick> now) noexcept {
    // External callers retain the by-value boundary before any callback.
    return handle_snapshot(proof,nonce,now);
}
std::optional<DetachedServerReply> SignedReplyServer::handle_snapshot(SignedApiProof const& proof,
    ReplyChallenge const& nonce,std::optional<NetworkTick> now) noexcept {
    if(busy_||!ready_||retired_)return {};
    Busy busy(busy_);
    if(!observe_authority(now))return {};
    auto const token=proof.request.token;
    if(token.network!=bound_->network||token.lane!=TransportLane::http||token.session!=bound_->session||
       !token.operation||token.operation<=operation_)return {};
    if(provision_){
        if(proof.generation!=bound_->generation||proof.epoch!=bound_->epoch)return {};
        const auto accepted=std::exchange(accepted_operation_,0);
        if(accepted){
            if(accepted!=token.operation||!provision_->accepted_operation_current(*bound_,accepted))return {};
        }else if(!provision_->consume_operation(*bound_,token.operation,false))return {};
    }
    operation_=token.operation;
    // The accepted token has already consumed its shared watermark. A
    // validly signed but differently authorized request must not reach
    // ingress, status callbacks, mock STOP or response signing.
    const auto intent=std::exchange(reserved_intent_,ReservedIntent{});
    if(intent.operation!=ApiOperation{}&&
       (proof.request.operation!=intent.operation||
        proof.request.mode_generation!=intent.mode_generation||
        proof.request.expiry!=intent.expiry))return {};
    if(!nonzero_auth_bytes(nonce))return {};
    // The proof references our caller-owned local snapshot, never external storage.
    // The ingress calls its private synchronous input adapter once; the
    // view is cleared on consumption and again on every scope exit.
    std::optional<DetachedServerReply> out;
    {
        const auto reply=[&]() noexcept {
            struct ClearStage {
                SignedApiProof const*& slot;
                ~ClearStage(){slot=nullptr;}
            } clear{staged_};
            staged_=&proof;
            return ingress_.handle(token,now);
        }();
        if(addressed_identity(network_.current(now),now)!=bound_->network||credentials_.current()!=bound_){retire();return {};}
        if(!dispatch_current())return {};
        out.emplace();
        if(!write_candidate_http_reply(out->response,reply,*now))return {};
    } // ApiReply no longer live when constructing the signing transcript.
    auto bytes=std::span(out->response.bytes).first(out->response.size);
    if(!decode_unverified_http_reply(bytes,proof.request.operation,true))return {};
    ReplyTranscript transcript;
    if(!write_reply_transcript(transcript,public_,proof,nonce,bytes))return {};
    unsigned long long length{};
    if(crypto_sign_detached(out->signature.data(),&length,transcript.bytes.data(),
       static_cast<unsigned long long>(transcript.size),secret_.data())!=0||length!=out->signature.size()){
        retire();return {};
    }
    return out;
}
}
