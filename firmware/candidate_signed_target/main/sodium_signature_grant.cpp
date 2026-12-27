#include "thm/api_signature_grant.hpp"
#include "sodium_verifier.hpp"
#include <sodium.h>
namespace thm::candidate {
namespace {
// Isolated alternative implementation of the existing grant's crypto helper.
// Enforce canonical prime-subgroup non-small-order public key and R point
// before detached Ed25519 verification. No algorithm substitution or fallback.
bool verify(ApiCredential const& c,SignedApiProof const& p) noexcept {
    static const thm::qualification::SodiumVerifier verifier;
    return verifier.ready()&&crypto_core_ed25519_is_valid_point(c.key.data())==1&&
        crypto_core_ed25519_is_valid_point(p.signature.data())==1&&verifier.verify_proof(c,p);
}
}
bool ApiSignatureGrant::authorize(ApiRequest const& r,NetworkTick now) noexcept {
    if(terminal_||(last_now_&&now<*last_now_)){terminal_=true;return false;}
    last_now_=now;
    if(!valid_api_request(r,now,ttl_)||addressed_identity(network_.current(now),now)!=r.token.network)return false;
    auto c=credentials_.current();
    if(!c||!c->generation||c->generation<generation_||!nonzero_auth_bytes(c->key)||!nonzero_auth_bytes(c->epoch)||
       c->network!=r.token.network||c->lane!=r.token.lane||c->session!=r.token.session||now>=c->expiry||r.expiry>c->expiry||
       (r.operation==ApiOperation::status&&!c->status)||(r.operation==ApiOperation::stop&&!c->stop))return false;
    if(c->generation==generation_&&r.token.operation<=last_operation_)return false;
    auto p=proof_.context&&proof_.read?proof_.read(proof_.context,r):std::nullopt;
    if(!p||p->generation!=c->generation||p->epoch!=c->epoch||p->request!=r||!verify(*c,*p))return false;
    if(addressed_identity(network_.current(now),now)!=r.token.network||credentials_.current()!=c)return false;
    generation_=c->generation;last_operation_=r.token.operation;return true;
}
ApiGrantPort ApiSignatureGrant::port() & noexcept {
    return {this,[](void* p,ApiRequest const& r,NetworkTick now) noexcept{return static_cast<ApiSignatureGrant*>(p)->authorize(r,now);}};
}
}
