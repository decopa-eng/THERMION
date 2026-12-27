#include "challenge_wire.hpp"
#include "thm/api_wire.hpp"
#include "thm/signed_api_ingress.hpp"
#include <string_view>
namespace thm::qualification {
using namespace candidate;
ChallengeAuthBytes challenge_auth(AuthKey const& pin,SignedApiProof const& proof,ReplyChallenge const& nonce) noexcept {
    constexpr std::string_view domain="THERMION-CHALLENGE-V1";
    static_assert(domain.size()+32+106+64+32==ChallengeAuthBytes{}.size());
    ChallengeAuthBytes out{};std::size_t i{};
    for(char c:domain)out[i++]=static_cast<std::uint8_t>(c);
    auto append=[&](auto const& arr){for(auto v:arr)out[i++]=v;};
    append(pin);append(encode_auth(proof));append(proof.signature);append(nonce);
    return out;
}
std::optional<ChallengeRequestBytes> encode_challenge_request(ChallengeRequest const& r) noexcept {
    if(r.proof.request.token.lane!=TransportLane::http||!nonzero_auth_bytes(r.challenge))return {};
    static_assert(1+api_wire_body_size+32+64==challenged_request_size);
    std::optional<ChallengeRequestBytes> out(std::in_place);
    (*out)[0]=1;
    if(!write_web_ui_proof(std::span(*out).subspan(1,api_wire_body_size),r.proof))return {};
    std::size_t i=1+api_wire_body_size;
    for(auto v:r.challenge)(*out)[i++]=v;
    for(auto v:r.binding)(*out)[i++]=v;
    return out;
}
std::optional<ChallengeRequest> decode_challenge_request(SessionToken t,std::span<std::uint8_t const> bytes,bool eof) noexcept {
    if(!eof||bytes.size()!=challenged_request_size||bytes[0]!=1||t.lane!=TransportLane::http)return {};
    auto proof=decode_signed_api(t,bytes.subspan(1,signed_api_request_size));if(!proof)return {};
    std::optional<ChallengeRequest> out(std::in_place);
    out->proof=*proof;
    std::size_t i=1+signed_api_request_size;
    for(auto& v:out->challenge)v=bytes[i++];
    for(auto& v:out->binding)v=bytes[i++];
    if(!nonzero_auth_bytes(out->challenge))return {};
    return out;
}
std::optional<ChallengeReplyBytes> encode_challenge_reply(std::span<std::uint8_t const> response,AuthSignature const& sig) noexcept {
    if(response.empty()||response.size()>192)return {};
    std::optional<ChallengeReplyBytes> out(std::in_place);
    out->bytes[out->size++]=1;
    out->bytes[out->size++]=static_cast<std::uint8_t>(response.size()>>8);
    out->bytes[out->size++]=static_cast<std::uint8_t>(response.size());
    for(auto v:response)out->bytes[out->size++]=v;
    for(auto v:sig)out->bytes[out->size++]=v;
    return out;
}
std::optional<VerifiedReplyClaim> finish_challenge_reply(SignedReplyVerifier& verifier,std::span<std::uint8_t const> bytes,bool eof,std::optional<NetworkTick> now) noexcept {
    auto invalid=[&](){return verifier.finish({}, {},false,now);};
    if(!eof||bytes.size()<68||bytes.size()>259||bytes[0]!=1)return invalid();
    auto length=(static_cast<std::size_t>(bytes[1])<<8)|bytes[2];
    if(!length||length>192||bytes.size()!=3+length+64)return invalid();
    AuthSignature sig{};
    for(std::size_t i=0;i<sig.size();++i)sig[i]=bytes[3+length+i];
    return verifier.finish(bytes.subspan(3,length),sig,true,now);
}
}
