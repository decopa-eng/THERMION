#pragma once
#include "web_asset.hpp"
namespace thm {
// Host-only response planning contract, not an HTTP parser or authorization
// provider. A trusted adapter must classify the entire request and enforce
// its own live admission/lifecycle before using any plan.
inline constexpr unsigned web_response_revision=2;
enum class WebMethod : std::uint8_t { invalid, get, head, unsupported };
enum class WebRoute : std::uint8_t { invalid, missing, preview };
enum class WebAdmission : std::uint8_t { denied, admitted };
struct WebPreviewRequest {
    WebAdmission admission{WebAdmission::denied};
    WebMethod method{WebMethod::invalid};
    WebRoute route{WebRoute::invalid};
    bool encoding_present{};
    std::string_view accept_encoding{};
};
class WebPreviewPlan final {
    std::uint16_t status_{400};
    bool send_body_{};
    explicit WebPreviewPlan(std::uint16_t status) noexcept : status_(status) {}
    friend WebPreviewPlan plan_web_preview(WebPreviewRequest const&) noexcept;
public:
    [[nodiscard]] unsigned status() const noexcept { return status_; }
    [[nodiscard]] bool send_body() const noexcept { return send_body_; }
    // HEAD has the same representation length as GET, but no body.
    [[nodiscard]] std::size_t content_length() const noexcept { return status_==200?web_asset_representation().body.size():0U; }
    [[nodiscard]] std::string_view content_type() const noexcept { return status_==200?web_asset_representation().content_type:std::string_view{}; }
    [[nodiscard]] std::string_view content_encoding() const noexcept { return status_==200?web_asset_representation().content_encoding:std::string_view{}; }
    [[nodiscard]] std::string_view cache_control() const noexcept { return "no-store"; }
    [[nodiscard]] std::string_view vary() const noexcept {
        return status_==200||status_==406 ? "Accept-Encoding" : "";
    }
    [[nodiscard]] std::string_view allow() const noexcept { return status_==405 ? "GET, HEAD" : ""; }
    [[nodiscard]] std::span<std::uint8_t const> chunk(std::size_t offset,std::size_t requested) const noexcept {
        return send_body_ ? web_asset_chunk(web_asset_representation(),offset,requested) : std::span<std::uint8_t const>{};
    }
};
static_assert(sizeof(WebPreviewPlan)<=4,"preview plan must not copy immutable representation metadata");
// No socket I/O, authentication, request parsing, command routing or
// transmission commitment. Rejection plans carry no asset bytes.
[[nodiscard]] WebPreviewPlan plan_web_preview(WebPreviewRequest const&) noexcept;
// Separate narrow OFFLINE wire profile, not a general HTTP or browser
// parser. Caller owns a complete immutable message and trusted admission.
// Exact HTTP/1.1, origin path, canonical Host, optional single
// Accept-Encoding field, final CRLF; no body, extra fields or pipelining.
// "/" is the sole preview route in this fixture. No listener, hostname
// resolution, authentication, transfer or command authority is created.
inline constexpr unsigned web_preview_wire_revision=1;
[[nodiscard]] WebPreviewPlan plan_web_preview_wire(WebAdmission admission,
    bool complete,std::string_view message) noexcept;
}
