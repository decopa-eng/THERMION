#include "candidate_printer.hpp"
#include "platform_clock.hpp"
#include "thm/snapmaker_status_request.hpp"
#include <sodium.h>
#include <type_traits>
namespace thm::qualification {
using namespace candidate;
namespace {
// Own the validated target across borrowed network callbacks; never retain
// caller token storage or leave the owned temporary request on an early return.
struct SensitiveStatusTarget {
    std::optional<SnapmakerStatusRequest> request;
    ~SensitiveStatusTarget(){if(request)sodium_memzero(request->bytes.data(),request->bytes.size());}
};
template<class T> void expire_field(pa::AdvisoryPatch<T>& field,std::uint64_t& revision,
    NetworkTick now,NetworkTick maximum_age) noexcept {
    // Match the model's inclusive age bound, with ordered subtraction.
    if(field&&(field->observed_at>now||now-field->observed_at>maximum_age)){
        field.reset();revision=0;
    }
}
}
bool CandidatePrinter::select(NetworkStatusPort network,pa::AdvisoryConfig config,
    std::string_view serial,SnapmakerProfile profile) noexcept {
    if(closed_||owner_.index()!=0||!network.context||!network.read||
       !config.source.model||!config.source.firmware||!config.maximum_age||
       !config.activity_supported||!config.progress_supported||config.chamber_supported)return false;
    using P=pa::PrinterProvider;
    if(config.source.provider!=P::bambu&&!serial.empty())return false;
    if(config.source.provider!=P::snapmaker&&profile!=SnapmakerProfile::unconfirmed)return false;
    network_=network;
    switch(config.source.provider){
    case P::bambu:
        if(serial.empty()||serial.size()>bambu_serial_limit)return false;
        for(char ch:serial)if(!((ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')))return false;
        owner_.emplace<BambuReportOwner>(network,config,serial);return true;
    case P::klipper:
        owner_.emplace<MoonrakerOwner>(network,config);return true;
    case P::prusa:
        owner_.emplace<PrusaLinkOwner>(network,config);return true;
    case P::snapmaker:
        if(profile!=SnapmakerProfile::legacy_printing_only)return false;
        owner_.emplace<SnapmakerStatusOwner>(network,config,profile);return true;
    default:return false;
    }
}
bool CandidatePrinter::begin(NetworkIdentity id,std::uint64_t session,NetworkTick duration) noexcept {
    if(closed_||http_pending())return false;
    const auto now=platform_monotonic_tick();
    if(!now){close();return false;}
    const auto expiry=platform_deadline(now,duration);
    return expiry&&begin_at(id,session,*expiry,*now);
}
bool CandidatePrinter::begin_at(NetworkIdentity id,std::uint64_t session,NetworkTick expiry,NetworkTick now) noexcept {
    const bool accepted=std::visit([&](auto& owner) noexcept {
        if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return false;
        else return owner.begin(id,session,expiry,now);
    },owner_);
    if(accepted){
        session_network_=id;session_=session;session_deadline_=expiry;last_operation_=0;
    }
    return accepted;
}
bool CandidatePrinter::submit(SessionToken token,std::span<std::uint8_t const> frame,NetworkTick duration) noexcept {
    if(closed_||http_pending())return false;
    const auto now=platform_monotonic_tick();
    if(!now){close();return false;}
    const auto expiry=platform_deadline(now,duration);
    return expiry&&submit_at(token,frame,*expiry,*now);
}
bool CandidatePrinter::submit_at(SessionToken token,std::span<std::uint8_t const> frame,NetworkTick expiry,NetworkTick now) noexcept {
    bool retire=false;
    const bool accepted=std::visit([&](auto& owner) noexcept {
        if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return false;
        else {
            if(frame.empty()||frame.size()>session_capacity||
               owner.start(token,frame.size(),expiry,now)!=SessionResult::accepted)return false;
            if(owner.fragment(token,0,frame,true,now)!=SessionResult::complete||
               !owner.ingest(token,now)||owner.notify(token,true,now)!=SessionResult::notified){
                retire=true;return false;
            }
            return true;
        }
    },owner_);
    // Destroy only the selected provider after its visitor returns. Do not
    // signal a missing clock through the shared borrowed network owner:
    // that could retire unrelated users of the same network status.
    // The provider's start/fragment/ingest/notify callbacks all use the
    // original receipt tick. They may consume the budget before returning.
    // A serialized caller must never observe successful late publication.
    if(retire||(accepted&&!platform_within_deadline(platform_monotonic_tick(),now,expiry))){
        close();return false;
    }
    if(accepted)last_operation_=token.operation;
    return accepted;
}
NativeAdvisory CandidatePrinter::view() noexcept {
    // Return the same named snapshot on every path so the compiler can
    // construct it directly in caller storage instead of copying a large
    // per-call aggregate. A closed owner still does not sample the clock.
    const auto now=closed_?std::nullopt:platform_monotonic_tick();
    if(!now&&!closed_)close();
    NetworkTick maximum_age{};
    auto result=now?std::visit([&](auto& owner) noexcept -> NativeAdvisory {
        if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return {};
        else {
            maximum_age=owner.maximum_age();
            return owner.view(now);
        }
    },owner_):NativeAdvisory{};
    if(!now)return result;
    // A passive display read can be the first observer of session loss.
    // Its borrowed network callback may also cross a previously admitted
    // session or HTTP cutoff while still returning a valid entry receipt.
    // No extra provider call or synthetic bad clock through the shared
    // network; retire only this provider after the visitor has returned.
    const auto after=platform_monotonic_tick();
    if(!after||*after<*now||
       (session_&&*now<session_deadline_&&*after>=session_deadline_)||
       (http_pending()&&(result.network!=session_network_||*after>=http_deadline_))){
        close();
        result={};
        return result;
    }
    // A session already expired at entry, with no owned transport, still
    // follows the provider's ordinary explicit higher-ID renewal contract.
    // A live session does not extend field freshness. Filter the copied
    // publication using its original observations, not a second provider
    // read or a refreshed timestamp. Keep the actual entry evaluation tick
    // and session identity; stale fields alone never retire the transport.
    expire_field(result.observation.activity,result.revisions.activity,*after,maximum_age);
    expire_field(result.observation.progress_permille,result.revisions.progress,*after,maximum_age);
    expire_field(result.observation.chamber_milli_c,result.revisions.chamber,*after,maximum_age);
    return result;
}
bool CandidatePrinter::begin_http(OwnedStream&& stream,SessionToken token,NetworkTick duration,
    std::string_view snapmaker_token) noexcept {
    return begin_http_raw(static_cast<OwnedStream&&>(stream),0,token,duration,snapmaker_token);
}
bool CandidatePrinter::begin_http_local(std::uint16_t port,SessionToken token,NetworkTick duration,
    std::string_view snapmaker_token) noexcept {
    return port&&begin_http_raw(OwnedStream{},port,token,duration,snapmaker_token);
}
bool CandidatePrinter::begin_http_raw(OwnedStream&& stream,std::uint16_t port,SessionToken token,
    NetworkTick duration,std::string_view snapmaker_token) noexcept {
    if(closed_||http_pending()||token.lane!=TransportLane::http||!token.operation||
       !duration||duration>1000000||(port?stream.valid():!stream.valid()))return false;
    std::optional<ReadOnlyQuery> query;
    if(std::holds_alternative<PrusaLinkOwner>(owner_))query=ReadOnlyQuery::prusalink_status;
    if(std::holds_alternative<MoonrakerOwner>(owner_))query=ReadOnlyQuery::moonraker_status;
    const bool snapmaker=std::holds_alternative<SnapmakerStatusOwner>(owner_);
    if(snapmaker?snapmaker_token.empty():(!query||!snapmaker_token.empty()))return false;
    SensitiveStatusTarget target{snapmaker?
        make_snapmaker_status_request(SnapmakerProfile::legacy_printing_only,snapmaker_token):std::nullopt};
    if(snapmaker&&!target.request)return false;
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,duration);
    if(!deadline)return false;
    if(!prepare_http_session(token,*now,*deadline))return false;
    auto& http=http_.emplace<PrinterHttpExchange>(network_);http_deadline_=*deadline;
    const bool begun=snapmaker?
        http.begin_path(static_cast<OwnedStream&&>(stream),target.request->target(),token,*deadline,now,port):
        port?http.begin_local(port,*query,token,*deadline,now):
        http.begin(static_cast<OwnedStream&&>(stream),*query,token,*deadline,now);
    if(!begun){
        close();return false;
    }
    return true;
}
bool CandidatePrinter::prepare_http_session(SessionToken token,NetworkTick now,NetworkTick deadline) noexcept {
    if(session_&&now<session_deadline_){
        if(token.network!=session_network_||token.session!=session_||
           token.operation<=last_operation_||deadline>session_deadline_)return false;
        // A recorded session is not a live lease.
        const auto live=std::visit([&](auto& owner) noexcept -> NativeAdvisory {
            if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return {};
            else return owner.view(now);
        },owner_);
        return live.network==token.network;
    }
    return token.operation==1&&begin_at(token.network,token.session,deadline,now);
}
#ifdef ESP_PLATFORM
bool CandidatePrinter::restart_periodic(NetworkIdentity id,std::uint64_t session,NetworkTick deadline) noexcept {
    if(closed_||http_pending()||!session_||id!=session_network_||session<=session_)return false;
    const auto now=platform_monotonic_tick();
    if(!now||deadline<=*now)return false;
    const bool accepted=std::visit([&](auto& owner) noexcept {
        using T=std::remove_cvref_t<decltype(owner)>;
        if constexpr(std::is_same_v<T,MoonrakerOwner>||std::is_same_v<T,PrusaLinkOwner>)
            return owner.restart(id,session,deadline,now);
        else return false;
    },owner_);
    if(!accepted){close();return false;}
    session_=session;session_deadline_=deadline;last_operation_=0;
    return true;
}
bool CandidatePrinter::begin_tls_local(std::uint16_t port,std::string_view name,std::span<unsigned char const> ca,
    TlsWallTimePort wall,SessionToken token,NetworkTick duration) noexcept {
    return begin_tls_raw(port,name,ca,wall,token,duration,{},{});
}
bool CandidatePrinter::begin_tls_lan(LanTlsEndpoint endpoint,std::string_view name,std::span<unsigned char const> ca,
    TlsWallTimePort wall,LanTlsTrustPort trust,SessionToken token,NetworkTick duration,NetworkTick absolute_limit) noexcept {
    return valid_lan_endpoint(endpoint)&&trust.configured()&&
        begin_tls_raw(endpoint.port,name,ca,wall,token,duration,endpoint,trust,absolute_limit);
}
bool CandidatePrinter::begin_tls_raw(std::uint16_t port,std::string_view name,std::span<unsigned char const> ca,
    TlsWallTimePort wall,SessionToken token,NetworkTick duration,LanTlsEndpoint endpoint,LanTlsTrustPort trust,NetworkTick absolute_limit) noexcept {
    // Match the concrete TLS adapter's name contract before provider/session
    // callbacks can consume admission or retire an otherwise valid printer.
    if(closed_||http_pending()||!port||!valid_tls_name(name)||ca.empty()||ca.size()>4096||
       !wall.context||!wall.read||token.lane!=TransportLane::http||!token.operation||!token.session||
       !token.network.link||!token.network.address||!duration||duration>1000000)return false;
    std::optional<ReadOnlyQuery> query;
    if(std::holds_alternative<PrusaLinkOwner>(owner_))query=ReadOnlyQuery::prusalink_status;
    if(std::holds_alternative<MoonrakerOwner>(owner_))query=ReadOnlyQuery::moonraker_status;
    if(!query)return false;
    // Freeze caller name before the provider's borrowed network callbacks.
    std::array<char,64> frozen{};
    for(std::size_t i=0;i<name.size();++i)frozen[i]=name[i];
    const auto now=platform_monotonic_tick();
    auto deadline=platform_deadline(now,duration);
    if(deadline&&absolute_limit&&*deadline>absolute_limit)deadline=absolute_limit;
    if(!deadline||*deadline<=*now||!prepare_http_session(token,*now,*deadline))return false;
    auto& tls=http_.emplace<SdkLocalTls>(network_,wall);http_deadline_=*deadline;
    const std::string_view expected{frozen.data(),name.size()};
    const bool started=endpoint.peer?
        tls.begin_lan_status_until(endpoint,expected,ca,trust,*query,token,*now,*deadline,true):
        tls.begin_status_until(port,expected,ca,*query,token,*now,*deadline,true);
    if(!started){
        close();return false;
    }
    return true;
}
#endif
PrinterHttpProgress CandidatePrinter::step_http() noexcept {
    using P=PrinterHttpProgress;
    if(closed_||!http_pending())return P::refused;
    auto progress=P::refused;
    if(auto* plain=std::get_if<PrinterHttpExchange>(&http_))progress=plain->step(platform_monotonic_tick());
#ifdef ESP_PLATFORM
    else if(auto* tls=std::get_if<SdkLocalTls>(&http_)){
        const auto p=tls->step_status();
        if(p==SdkTlsQueryProgress::pending)progress=P::pending;
        else if(p==SdkTlsQueryProgress::delivered)progress=P::delivered;
    }
#endif
    if(progress==P::pending)return progress;
    if(progress!=P::delivered){close();return P::refused;}
    const auto received=platform_monotonic_tick();
    // Both transports write into one result buffer; no optional-return
    // assignment temporaries. Retire the transport before provider callbacks.
    SessionPayload payload{};
    bool taken=false;
    if(auto* plain=std::get_if<PrinterHttpExchange>(&http_))taken=plain->take_into(payload,received);
#ifdef ESP_PLATFORM
    else if(auto* tls=std::get_if<SdkLocalTls>(&http_))taken=tls->take_query_into(payload);
#endif
    http_.emplace<std::monostate>();
    const auto now=platform_monotonic_tick();
    if(!taken||!received||!platform_within_deadline(now,*received,http_deadline_)||
       !submit_at(payload.token,{payload.bytes.data(),payload.size},http_deadline_,*now)){
        close();return P::refused;
    }
    return P::delivered;
}
void CandidatePrinter::cancel_http() noexcept {
    if(http_pending())close();
}
void CandidatePrinter::close() noexcept {
    http_.emplace<std::monostate>();closed_=true;
    session_network_={};session_=last_operation_=session_deadline_=0;
    owner_.emplace<std::monostate>();
}
}
