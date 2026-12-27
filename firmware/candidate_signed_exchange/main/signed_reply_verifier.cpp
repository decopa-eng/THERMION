#include "signed_reply_verifier.hpp"
#include <sodium.h>
#include <string_view>
namespace thm::qualification {
using namespace candidate;
namespace {
bool valid_request(SignedApiProof const& p) noexcept {
    auto const& r=p.request;
    return p.generation&&nonzero_auth_bytes(p.epoch)&&r.token.lane==TransportLane::http&&
        r.token.network.link&&r.token.network.address&&r.token.session&&r.token.operation&&r.expiry&&
        ((r.operation==ApiOperation::status&&!r.mode_generation)||(r.operation==ApiOperation::stop&&r.mode_generation));
}
}
bool write_reply_transcript(ReplyTranscript& out,AuthKey const& server,SignedApiProof const& request,
    ReplyChallenge const& nonce,std::span<std::uint8_t const> response) noexcept {
    constexpr std::string_view domain="THERMION-REPLY-V1";
    static_assert(domain.size()+32+106+64+32+2+192==445);
    out.bytes.fill(0);out.size=0;
    if(!nonzero_auth_bytes(server)||!nonzero_auth_bytes(nonce)||!valid_request(request)||
       response.empty()||response.size()>192)return false;
    for(char c:domain)out.bytes[out.size++]=static_cast<std::uint8_t>(c);
    auto append=[&](auto const& data){for(auto c:data)out.bytes[out.size++]=c;};
    append(server);append(encode_auth(request));append(request.signature);append(nonce);
    out.bytes[out.size++]=static_cast<std::uint8_t>(response.size()>>8);
    out.bytes[out.size++]=static_cast<std::uint8_t>(response.size());
    append(response);return true;
}
std::optional<ReplyTranscript> encode_reply_transcript(AuthKey const& server,SignedApiProof const& request,
    ReplyChallenge const& nonce,std::span<std::uint8_t const> response) noexcept {
    std::optional<ReplyTranscript> out(std::in_place);
    if(!write_reply_transcript(*out,server,request,nonce,response))return {};
    return out;
}
SignedReplyVerifier::SignedReplyVerifier(AuthKey const& server,SignedApiProof const& request,
    ReplyChallenge const& nonce,NetworkTick deadline,std::optional<NetworkTick> now) noexcept:
    server_(server),request_(request),challenge_(nonce),start_(now.value_or(0)),deadline_(deadline),
    pending_(now&&*now<deadline&&nonzero_auth_bytes(server)&&nonzero_auth_bytes(nonce)&&valid_request(request)){}
std::optional<VerifiedReplyClaim> SignedReplyVerifier::finish(std::span<std::uint8_t const> response,
    AuthSignature const& signature,bool eof,std::optional<NetworkTick> now) noexcept {
    if(!pending_)return {};
    pending_=false; // Even malformed attempts consume the local reservation.
    if(!now||*now<start_||*now>=deadline_)return {};
    auto decoded=decode_unverified_http_reply(response,request_.request.operation,eof);
    if(!decoded)return {};
    ReplyTranscript message;
    if(!write_reply_transcript(message,server_,request_,challenge_,response)||
       sodium_init()<0||crypto_core_ed25519_is_valid_point(server_.data())!=1||
       crypto_core_ed25519_is_valid_point(signature.data())!=1)return {};
    if(crypto_sign_verify_detached(signature.data(),message.bytes.data(),
        static_cast<unsigned long long>(message.size),server_.data())!=0)return {};
    return VerifiedReplyClaim{*decoded};
}
}
