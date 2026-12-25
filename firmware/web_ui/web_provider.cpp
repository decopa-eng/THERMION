#include "web_provider.hpp"
#include <array>
namespace thm {
WebTransportPort WebPreviewProvider::bind() noexcept {
    if(phase_!=Phase::unbound||!scope_.connection||!scope_.request||
       !raw_.valid_now||!raw_.send||!raw_.release)return {};
    phase_=Phase::headers;
    return {this,headers,body,close};
}
WebBodyWrite WebPreviewProvider::transmit(std::span<std::byte const> bytes,bool header) noexcept {
    if(!raw_.valid_now(raw_.context,scope_)){phase_=Phase::faulted;return {};}
    auto const r=raw_.send(raw_.context,scope_,bytes);
    // A revoked or expired operation is never credited as successful even
    // if the backend accepted bytes. Abort, not a retry of uncertain output.
    if(!raw_.valid_now(raw_.context,scope_)){phase_=Phase::faulted;return {};}
    if(r.outcome==WebRawOutcome::no_progress&&r.bytes==0)return {WebIo::blocked,0};
    if(r.outcome!=WebRawOutcome::accepted||!r.bytes||r.bytes>bytes.size()||
       (header&&r.bytes!=bytes.size())){
        phase_=Phase::faulted;return {};
    }
    return {WebIo::committed,r.bytes};
}
WebIo WebPreviewProvider::headers(void* context,WebTransferScope scope,WebPreviewPlan const& plan) noexcept {
    auto& p=*static_cast<WebPreviewProvider*>(context);
    if(scope!=p.scope_||p.phase_!=Phase::headers)return WebIo::failed;
    // Encoder writes every byte of its returned prefix; failure sends nothing.
    // Do not clear the unused tail: only the validated prefix reaches raw_.send.
    std::array<char,web_wire_provider_capacity> buffer;
    auto const n=write_web_preview_header(plan,buffer);
    if(!n||n>buffer.size()){p.phase_=Phase::faulted;return WebIo::failed;}
    auto const r=p.transmit(std::as_bytes(std::span<char const>{buffer.data(),n}),true);
    if(r.result==WebIo::committed)p.phase_=Phase::body;
    return r.result;
}
WebBodyWrite WebPreviewProvider::body(void* context,WebTransferScope scope,std::span<std::uint8_t const> bytes) noexcept {
    auto& p=*static_cast<WebPreviewProvider*>(context);
    if(scope!=p.scope_||p.phase_!=Phase::body)return {};
    if(bytes.empty()||bytes.size()>512){p.phase_=Phase::faulted;return {};}
    return p.transmit(std::as_bytes(bytes),false);
}
bool WebPreviewProvider::close(void* context,WebTransferScope scope,WebClose disposition) noexcept {
    auto& p=*static_cast<WebPreviewProvider*>(context);
    if(scope!=p.scope_||p.phase_==Phase::unbound||p.phase_==Phase::closed)return false;
    p.phase_=Phase::closed;
    auto const result=p.raw_.release(p.raw_.context,scope,disposition);
    switch(result){
    case WebProviderRelease::confirmed:case WebProviderRelease::deferred:case WebProviderRelease::failed:
        p.release_=result;break;
    default:p.release_=WebProviderRelease::failed;break;
    }
    return p.release_==WebProviderRelease::confirmed;
}
}
