#include "thm/api_wire.hpp"
namespace thm::candidate {
bool write_web_ui_proof(std::span<std::uint8_t> out,SignedApiProof const& p) noexcept {
    auto const& r=p.request;
    if(out.size()!=api_wire_body_size||!p.generation||!nonzero_auth_bytes(p.epoch)||!valid_api_request(r,0,r.expiry))return false;
    out[0]=2;out[1]=static_cast<std::uint8_t>(r.operation);
    auto put=[&](std::size_t at,std::uint64_t v){for(std::size_t i=8;i>0;--i){out[at+i-1]=static_cast<std::uint8_t>(v);v>>=8U;}};
    put(2,r.mode_generation);put(10,r.expiry);put(18,p.generation);
    for(std::size_t i=0;i<p.epoch.size();++i)out[26+i]=p.epoch[i];
    for(std::size_t i=0;i<p.signature.size();++i)out[58+i]=p.signature[i];
    return true;
}
std::optional<SessionPayload> encode_web_ui_proof(SignedApiProof const& p) noexcept {
    std::optional<SessionPayload> out(std::in_place,SessionPayload{p.request.token,api_wire_body_size,{}});
    if(!write_web_ui_proof(std::span(out->bytes).first(api_wire_body_size),p))return {};
    return out;
}
}
