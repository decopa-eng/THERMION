#include "thm/api_wire.hpp"
namespace thm::candidate {
std::optional<SessionPayload> encode_web_ui_proof(SignedApiProof const& p) noexcept {
    auto const& r=p.request;
    if(!p.generation||!nonzero_auth_bytes(p.epoch)||!valid_api_request(r,0,r.expiry))return {};
    SessionPayload out{r.token,api_wire_body_size,{}};
    out.bytes[0]=2;out.bytes[1]=static_cast<std::uint8_t>(r.operation);
    auto put=[&](std::size_t at,std::uint64_t v){for(std::size_t i=8;i>0;--i){out.bytes[at+i-1]=static_cast<std::uint8_t>(v);v>>=8U;}};
    put(2,r.mode_generation);put(10,r.expiry);put(18,p.generation);
    for(std::size_t i=0;i<p.epoch.size();++i)out.bytes[26+i]=p.epoch[i];
    for(std::size_t i=0;i<p.signature.size();++i)out.bytes[58+i]=p.signature[i];
    return out;
}
}
