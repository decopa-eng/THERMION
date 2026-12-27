#include "thm/api_signature_grant.hpp"
#include <openssl/evp.h>
#include <memory>
namespace thm::candidate {
namespace {
bool verify(ApiCredential const& c,SignedApiProof const& p) noexcept {
    std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> key(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519,nullptr,c.key.data(),c.key.size()),EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    auto data=encode_auth(p);
    return key&&ctx&&EVP_DigestVerifyInit(ctx.get(),nullptr,nullptr,nullptr,key.get())==1&&
        EVP_DigestVerify(ctx.get(),p.signature.data(),p.signature.size(),data.data(),data.size())==1;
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
