#include "thm/signed_api_ingress.hpp"
#include <utility>
namespace thm::candidate {
std::optional<SignedApiProof> decode_signed_api(SessionToken token,std::span<std::uint8_t const> bytes) noexcept {
    if(bytes.size()!=signed_api_request_size||bytes[0]!=2)return {};
    auto r=decode_api_request_fields(token,bytes.subspan(1,api_request_size-1));if(!r)return {};
    std::optional<SignedApiProof> proof(std::in_place);proof->request=*r;
    for(std::size_t i=18;i<26;++i)proof->generation=(proof->generation<<8U)|bytes[i];
    for(std::size_t i=0;i<proof->epoch.size();++i)proof->epoch[i]=bytes[26+i];
    for(std::size_t i=0;i<proof->signature.size();++i)proof->signature[i]=bytes[58+i];
    if(!proof->generation||!nonzero_auth_bytes(proof->epoch))return {};
    return proof;
}
std::optional<SignedApiProof> decode_signed_api(SessionPayload const& p) noexcept {
    if(p.size!=signed_api_request_size)return {};
    return decode_signed_api(p.token,std::span(p.bytes).first(signed_api_request_size));
}
NetworkStatusPort SignedApiIngress::scoped_network() noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
        auto& s=*static_cast<SignedApiIngress*>(p);
        if(!s.busy_||!s.bound_||!now||s.tick_!=now)return {};
        auto live=s.network_.current(now);
        // Read credentials after the network callback, including the last
        // network recheck performed by the actual STOP owner.
        if(s.credentials_.current()!=s.bound_)return {};
        return live;
    }};
}
ApiProofSource SignedApiIngress::proof_source() noexcept {
    return {this,[](void* p,ApiRequest const& r) noexcept -> std::optional<SignedApiProof>{
        auto& s=*static_cast<SignedApiIngress*>(p);
        return s.busy_&&s.proof_&&s.proof_->request==r?s.proof_:std::nullopt;
    }};
}
SessionReadPort SignedApiIngress::staged_input() noexcept {
    return {this,[](void* p,SessionToken t,std::optional<NetworkTick> now) noexcept -> std::optional<SessionPayload>{
        auto& s=*static_cast<SignedApiIngress*>(p);
        if(!s.busy_||!s.pending_||s.pending_->token!=t||!now||s.tick_!=now)return {};
        return std::exchange(s.pending_,std::nullopt);
    }};
}
SignedApiIngress::SignedApiIngress(TransportLane lane,SessionReadPort input,NetworkStatusPort network,
    CredentialPort credentials,ApiStatusPort status,thm::MockModes& modes,NetworkTick ttl) noexcept:
    input_(SessionConsumer::api,lane,input),network_(network),credentials_(credentials),
    grant_(credentials,proof_source(),scoped_network(),ttl),stop_(modes,scoped_network(),grant_.port(),ttl),
    ingress_(lane,staged_input(),scoped_network(),grant_.port(),status,stop_.port(),ttl){}
ApiReply SignedApiIngress::handle(SessionToken t,std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    busy_=true;
    struct Cleanup {SignedApiIngress& s;~Cleanup(){s.bound_.reset();s.proof_.reset();s.pending_.reset();s.tick_.reset();s.busy_=false;}} cleanup{*this};
    auto p=input_.read(t,now);if(!p||!now)return {};
    proof_=decode_signed_api(*p);if(!proof_)return {};
    bound_=credentials_.current();if(!bound_)return {};
    if(bound_->generation!=proof_->generation||bound_->epoch!=proof_->epoch)return {};
    tick_=now;pending_=SessionPayload{t,api_request_size,{}};
    for(std::size_t i=0;i<api_request_size;++i)pending_->bytes[i]=p->bytes[i];
    pending_->bytes[0]=1;
    auto reply=ingress_.handle(t,now);
    // No status disclosure after credential change during the status callback.
    if(reply.outcome==ApiOutcome::status_available&&credentials_.current()!=bound_)return {};
    return reply;
}
}
