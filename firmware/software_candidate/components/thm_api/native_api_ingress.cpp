#include "thm/native_api_ingress.hpp"
namespace thm::candidate {
std::optional<ApiRequest> decode_api_request_fields(SessionToken token,std::span<std::uint8_t const> fields) noexcept {
    if(fields.size()!=api_request_size-1)return {};
    auto u64=[&](std::size_t offset){std::uint64_t v{};for(std::size_t i=0;i<8;++i)v=(v<<8U)|fields[offset+i];return v;};
    ApiRequest r{token,static_cast<ApiOperation>(fields[0]),u64(1),u64(9)};
    if(!valid_api_request(r,0,r.expiry))return {};
    return r;
}
std::optional<ApiRequest> decode_api_request(SessionPayload const& p) noexcept {
    if(p.size!=api_request_size||p.bytes[0]!=1)return {};
    return decode_api_request_fields(p.token,std::span(p.bytes).subspan(1,api_request_size-1));
}
ApiReply NativeApiIngress::handle(SessionToken t,std::optional<NetworkTick> now) const noexcept {
    auto p=session_.read(t,now);if(!p)return {};
    auto r=decode_api_request(*p);if(!r)return {};
    return dispatch(*r,now);
}
ApiReply NativeApiIngress::dispatch(ApiRequest request,std::optional<NetworkTick> now) const noexcept {
    const auto t=request.token;
    if(!valid_api_request(request,now,ttl_)||addressed_identity(network_.current(now),now)!=t.network)return {};
    if(request.operation==ApiOperation::stop)return stop_.stop(request,now)?ApiReply{ApiOutcome::stop_applied_mock,{}}:ApiReply{};
    if(!grants_.authorized(request,*now)||addressed_identity(network_.current(now),now)!=t.network)return {};
    auto s=status_.current(now);
    if(!s||s->captured_at>*now||!s->mode.generation||
       addressed_identity(network_.current(now),now)!=t.network)return {};
    auto const& v=s->mode;
    switch(v.intent){
    case thm::MockIntent::stopped:if(v.expires_at||(v.terminal&&v.ready))return {};break;
    case thm::MockIntent::manual_heat:case thm::MockIntent::local_auto:
    case thm::MockIntent::user_fan:case thm::MockIntent::drying:
        if(!v.ready||v.terminal||!v.expires_at||*v.expires_at<=*now)return {};
        break;
    default:return {};
    }
    return {ApiOutcome::status_available,s};
}
}
