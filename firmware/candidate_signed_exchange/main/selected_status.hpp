#pragma once
#include "web_response.hpp"
namespace thm::qualification {
// Selected unconfigured profile only. No sensor values, live network
// information, physical output observation, control or provider authority.
// "stale" means a prior successful mock denial is no longer valid (e.g.
// STOP), not a timed measurement. Neither missing nor stale is a zero.
enum class SelectedStatus : std::uint8_t {
    owner_invalid, provider_invalid, unavailable, stale, mock_denial_observed
};
template<class Root>
[[nodiscard]] SelectedStatus selected_status(Root const& root) noexcept {
    if(!root.owner_available()||!root.inhibited())return SelectedStatus::owner_invalid;
    if(!root.providers_unavailable())return SelectedStatus::provider_invalid;
    if(root.thermal_denial_observed())return SelectedStatus::mock_denial_observed;
    return root.thermal_denial_seen()?SelectedStatus::stale:SelectedStatus::unavailable;
}
// Local text and the typed fixture API are views of the same disposition.
// Distinct immutable tokens preserve the existing pointer identity sink;
// stale evidence cannot be substituted for fresh or never-observed data.
inline constexpr char selected_runtime_boot_report[]=
    "THERMION_SELECTED_RUNTIME INHIBITED_UNCONFIGURED board=unqualified "
    "sensor=unavailable heater=unobserved fan=unobserved wifi=unconfigured "
    "display=disabled api=unavailable printer=unconfigured thermal=mock_denial_observed physical_acceptance=not_verified";
inline constexpr char selected_runtime_unavailable_report[]=
    "THERMION_SELECTED_RUNTIME INHIBITED_WITNESS_UNAVAILABLE board=unqualified "
    "sensor=unavailable heater=unobserved fan=unobserved wifi=unconfigured "
    "display=disabled api=unavailable printer=unconfigured thermal=unavailable physical_acceptance=not_verified";
inline constexpr char selected_runtime_stale_report[]=
    "THERMION_SELECTED_RUNTIME INHIBITED_WITNESS_UNAVAILABLE board=unqualified "
    "sensor=unavailable heater=unobserved fan=unobserved wifi=unconfigured "
    "display=disabled api=unavailable printer=unconfigured thermal=stale physical_acceptance=not_verified";
[[nodiscard]] inline constexpr char const* selected_status_report(SelectedStatus state) noexcept {
    switch(state){
    case SelectedStatus::mock_denial_observed:return selected_runtime_boot_report;
    case SelectedStatus::unavailable:return selected_runtime_unavailable_report;
    case SelectedStatus::stale:return selected_runtime_stale_report;
    default:return nullptr;
    }
}
// A complete, bounded synthetic local status request envelope. No
// general HTTP parser, peer authentication, socket or route registration.
// Headers, bodies, query strings, partial input and pipelines are refused;
// only an exact canonical host/path/version and uppercase method token.
// The owner gate is checked before examining any untrusted request bytes.
inline constexpr std::size_t selected_status_request_limit=64;
[[nodiscard]] inline constexpr WebMethod selected_status_request_method(std::string_view wire) noexcept {
    constexpr std::string_view tail=" /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    if(wire.size()>selected_status_request_limit||!wire.ends_with(tail))
        return WebMethod::invalid;
    wire.remove_suffix(tail.size());
    if(wire.empty()||wire.size()>16)return WebMethod::invalid;
    for(char ch:wire)if(ch<'A'||ch>'Z')return WebMethod::invalid;
    if(wire=="GET")return WebMethod::get;
    if(wire=="HEAD")return WebMethod::head;
    return WebMethod::unsupported;
}
// Non-copyable borrowed response of a synchronous local web/API sink.
// NOT a network route, wire/parser, session, permission or durable snapshot.
// Only the root can mint one and it never leaves the guarded owner call.
// A trusted sink must not retain a pointer, view or invoke raw root APIs.
// Even with an observed denial, transport/API admission remains unavailable.
class SelectedRuntimeRoot;
class SelectedStatusResponse final {
    friend class SelectedRuntimeRoot;
    SelectedStatus state_{SelectedStatus::owner_invalid};
    std::uint16_t code_{403};
    bool body_{};
    constexpr SelectedStatusResponse(SelectedStatus state,WebMethod method,bool approved) noexcept {
        if(!approved||!selected_status_report(state))return;
        if(method==WebMethod::unsupported){code_=405;return;}
        if(method!=WebMethod::get&&method!=WebMethod::head){code_=400;return;}
        state_=state;code_=200;body_=method==WebMethod::get;
    }
    // Shared invariant fields are identical in all three fixed, bounded
    // representations. null denotes no measurement, never a zero reading.
    [[nodiscard]] constexpr std::string_view representation() const noexcept {
#define THM_SELECTED_STATUS_JSON_PREFIX "{\"schema\":1,\"scope\":\"selected_local_fixture\",\"logical_stop\":\"asserted_mock\",\"board\":\"unqualified\",\"sensor\":\"unavailable\",\"temperature\":null,\"heater\":\"unobserved\",\"fan\":\"unobserved\",\"wifi\":\"unconfigured\",\"display\":\"disabled\",\"api\":\"unavailable\",\"printer\":\"unconfigured\",\"transport\":\"unavailable\",\"physical_acceptance\":\"not_verified\",\"thermal\":"
        switch(state_){
        case SelectedStatus::mock_denial_observed:
            return THM_SELECTED_STATUS_JSON_PREFIX "\"mock_denial_observed\",\"preview\":\"static_only\"}";
        case SelectedStatus::stale:
            return THM_SELECTED_STATUS_JSON_PREFIX "\"stale\",\"preview\":\"unavailable\"}";
        case SelectedStatus::unavailable:
            return THM_SELECTED_STATUS_JSON_PREFIX "\"unavailable\",\"preview\":\"unavailable\"}";
        default:return {};
        }
#undef THM_SELECTED_STATUS_JSON_PREFIX
    }
public:
    SelectedStatusResponse(SelectedStatusResponse const&)=delete;
    SelectedStatusResponse& operator=(SelectedStatusResponse const&)=delete;
    SelectedStatusResponse(SelectedStatusResponse&&)=delete;
    SelectedStatusResponse& operator=(SelectedStatusResponse&&)=delete;
    [[nodiscard]] constexpr unsigned status() const noexcept{return code_;}
    [[nodiscard]] constexpr SelectedStatus projection() const noexcept{return state_;}
    [[nodiscard]] constexpr std::string_view body() const noexcept{return body_?representation():std::string_view{};}
    [[nodiscard]] constexpr std::size_t content_length() const noexcept{return representation().size();}
    [[nodiscard]] constexpr std::string_view content_type() const noexcept{return code_==200?"application/json":"";}
    [[nodiscard]] constexpr std::string_view cache_control() const noexcept{return "no-store";}
    [[nodiscard]] constexpr std::string_view allow() const noexcept{return code_==405?"GET, HEAD":"";}
};
static_assert(sizeof(SelectedStatusResponse)<=8,"do not store/copy a second presentation buffer");
// A delivery result is deliberately not a reusable status capability or
// a physical/network acknowledgement. The callback gets borrowed bytes
// only in its original synchronous owner turn. It is trusted and non-reentrant.
enum class SelectedStatusDelivery : std::uint8_t { refused, delivered, sink_failed };
// Bounded local metadata intent. No user-owned encoding string or asset
// bytes survive admission. A 200 plan describes only the static fixture.
enum class SelectedPreviewEncoding : std::uint8_t { invalid, absent, gzip, identity };
[[nodiscard]] constexpr bool selected_preview_encoding_valid(SelectedPreviewEncoding e) noexcept {
    return e==SelectedPreviewEncoding::absent||e==SelectedPreviewEncoding::gzip||e==SelectedPreviewEncoding::identity;
}
class SelectedPreviewMetadata final {
    friend class SelectedRuntimeRoot;
    WebPreviewPlan plan_;
    WebMethod method_;
    SelectedStatus state_;
    SelectedPreviewMetadata(WebPreviewPlan plan,WebMethod method,SelectedStatus state) noexcept:
        plan_(plan),method_(method),state_(state){}
public:
    SelectedPreviewMetadata(SelectedPreviewMetadata const&)=delete;
    SelectedPreviewMetadata& operator=(SelectedPreviewMetadata const&)=delete;
    [[nodiscard]] unsigned status() const noexcept{return plan_.status();}
    [[nodiscard]] WebMethod method() const noexcept{return method_;}
    [[nodiscard]] SelectedStatus projection() const noexcept{return state_;}
    [[nodiscard]] std::size_t content_length() const noexcept{return plan_.content_length();}
    [[nodiscard]] std::string_view content_type() const noexcept{return plan_.content_type();}
    [[nodiscard]] std::string_view content_encoding() const noexcept{return plan_.content_encoding();}
    [[nodiscard]] std::string_view cache_control() const noexcept{return plan_.cache_control();}
    [[nodiscard]] std::string_view vary() const noexcept{return plan_.vary();}
    // Deliberately no chunk/body/plan access or transfer capability.
};
struct SelectedPreviewSink {
    void* context{};
    bool (*present)(void*,SelectedPreviewMetadata const&) noexcept{};
    [[nodiscard]] bool operator()(SelectedPreviewMetadata const& metadata) const noexcept {
        return present&&present(context,metadata);
    }
};
enum class SelectedReadRoute : std::uint8_t { invalid, status, preview };

struct SelectedStatusSink {
    void* context{};
    bool (*present)(void*,SelectedStatusResponse const&) noexcept{};
    [[nodiscard]] bool operator()(SelectedStatusResponse const& response) const noexcept {
        return present&&present(context,response);
    }
};
}
