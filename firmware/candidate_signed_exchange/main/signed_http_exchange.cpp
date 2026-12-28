#include "signed_http_exchange.hpp"
#include "candidate_http_response.hpp"
#include <string_view>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "lwip/sockets.h"
#else
#include <sys/socket.h>
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
// Candidate V2 binary response. Explicit values, not native enum ABI.
// STATUS: version, outcome=1, intent, flags, generation, capture, expiry.
// STOP: version, outcome=2. Integers are unsigned big-endian. No credentials.
bool write_candidate_http_reply(CandidateHttpResponse& out,ApiReply const& r,NetworkTick now) noexcept {
    out.bytes.fill(0);out.size=0;
    std::array<std::uint8_t,28> body{};std::size_t n=0;
    auto byte=[&](std::uint8_t v){body[n++]=v;};
    auto u64=[&](std::uint64_t v){for(unsigned shift=64;shift;){shift-=8;byte(static_cast<std::uint8_t>(v>>shift));}};
    byte(2);
    if(r.outcome==ApiOutcome::stop_applied_mock&&!r.status){byte(2);}
    else if(r.outcome==ApiOutcome::status_available&&r.status){
        auto const& s=*r.status;auto const& m=s.mode;
        if(!m.generation||s.captured_at>now|| (m.expires_at&&*m.expires_at<=now))return false;
        byte(1);
        switch(m.intent){
        case thm::MockIntent::stopped:if(m.expires_at||(m.terminal&&m.ready))return false;byte(0);break;
        case thm::MockIntent::manual_heat:byte(1);break;
        case thm::MockIntent::local_auto:byte(2);break;
        case thm::MockIntent::user_fan:byte(3);break;
        case thm::MockIntent::drying:byte(4);break;
        default:return false;
        }
        if(!m.stop_asserted()&&(!m.ready||m.terminal||!m.expires_at))return false;
        byte(static_cast<std::uint8_t>((m.ready?1U:0U)|(m.terminal?2U:0U)|(m.expires_at?4U:0U)));
        u64(m.generation);u64(s.captured_at);u64(m.expires_at.value_or(0));
    }else return false;
    constexpr std::string_view header="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: ";
    constexpr std::string_view suffix="\r\n\r\n";
    static_assert(header.size()+2+suffix.size()+28<=192);
    auto append=[&](std::string_view s){for(char c:s)out.bytes[out.size++]=static_cast<std::uint8_t>(c);};
    append(header);append(n==2?"2":"28");append(suffix);
    for(std::size_t i=0;i<n;++i)out.bytes[out.size++]=body[i];
    return true;
}
std::optional<CandidateHttpResponse> encode_candidate_http_reply(ApiReply const& r,NetworkTick now) noexcept {
    std::optional<CandidateHttpResponse> out(std::in_place);
    if(!write_candidate_http_reply(*out,r,now))return {};
    return out;
}
CredentialPort SignedHttpExchange::scoped_credentials() const noexcept {
    return {this,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& self=*static_cast<SignedHttpExchange const*>(p);
        auto live=self.credentials_.current();
        // The inner grant must never see a replacement credential on an
        // operation reserved under an older credential, even inside its
        // repeated authorization checks.
        return self.bound_&&live==self.bound_?live:std::nullopt;
    }};
}
SignedHttpExchange::SignedHttpExchange(NetworkStatusPort n,CredentialPort c,ApiStatusPort s,thm::MockModes& m,NetworkTick ttl) noexcept:
    network_(n),credentials_(c),owner_(n,scoped_credentials(),s,m,ttl){}
bool SignedHttpExchange::begin(int fd,SessionToken t,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(busy_||active_)return false;
    Busy busy(busy_);
    if(!owner_.begin(fd,t,expiry,now))return false;
    bound_=credentials_.current();
    if(!now||!bound_||!bound_->generation||!nonzero_auth_bytes(bound_->key)||
       !nonzero_auth_bytes(bound_->epoch)||bound_->network!=t.network||
       bound_->lane!=t.lane||bound_->session!=t.session||*now>=bound_->expiry||
       (!bound_->status&&!bound_->stop)){
        (void)owner_.cancel();clear();return false;
    }
    active_=t;fd_=fd;
    return true;
}
ExchangeProgress SignedHttpExchange::step(std::optional<NetworkTick> now) noexcept {
    if(busy_)return ExchangeProgress::closed_without_reply;
    Busy busy(busy_);
    // Retire before parsing or applying an operation on a changed credential.
    // Preserve the inner lifetime clock even when the socket is canceled.
    if(active_&&(!now||!bound_||*now>=bound_->expiry||
       credentials_.current()!=bound_||addressed_identity(network_.current(now),now)!=active_->network)){
        (void)owner_.cancel();clear();(void)owner_.step(now);
        return ExchangeProgress::closed_without_reply;
    }
    auto r=owner_.step(now);
    if(!active_)return ExchangeProgress::closed_without_reply;
    if(r.progress==SignedSocketProgress::pending)return ExchangeProgress::pending;
    auto const fd=fd_;
    auto const token=*active_;
    auto const bound=bound_;
    clear();
    if(r.progress!=SignedSocketProgress::finished||!now||!bound||
       r.reply.outcome==ApiOutcome::refused||*now>=bound->expiry||
       addressed_identity(network_.current(now),now)!=token.network||credentials_.current()!=bound)
        return ExchangeProgress::closed_without_reply;
    auto response=encode_candidate_http_reply(r.reply,*now);if(!response)return ExchangeProgress::closed_without_reply;
    // No deferred successful reply survives a credential/identity change.
    // Caller closes even on EAGAIN or partial send; no unbounded retry.
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    constexpr int flags=MSG_DONTWAIT;
#else
    constexpr int flags=MSG_DONTWAIT|MSG_NOSIGNAL;
#endif
    auto sent=send(fd,response->bytes.data(),response->size,flags);
    return sent>=0&&static_cast<std::size_t>(sent)==response->size?
        ExchangeProgress::replied:ExchangeProgress::write_failed;
}
bool SignedHttpExchange::cancel() noexcept {
    if(busy_||!active_)return false;
    Busy busy(busy_);
    auto cancelled=owner_.cancel();clear();return cancelled;
}
}
