#pragma once
#include "thm/bambu_report_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/snapmaker_status_observation.hpp"
#include <variant>
#include "printer_http_exchange.hpp"
#include "sdk_local_tls.hpp"
namespace thm::qualification {
// One selected read-only provider per application lifetime. In-place
// variant storage: no simultaneous provider objects, heap or fallback.
// Borrowed network owner outlives this instance. Serialized caller;
// no discovery, external socket connection, printer commands or thermal authority.
class CandidatePrinter final {
    friend class CandidateApplication;
    std::variant<std::monostate,candidate::BambuReportOwner,candidate::MoonrakerOwner,
        candidate::PrusaLinkOwner,candidate::SnapmakerStatusOwner> owner_{};
    candidate::NetworkStatusPort network_{};
    using HttpTransport=std::variant<std::monostate,PrinterHttpExchange
#ifdef ESP_PLATFORM
        ,SdkLocalTls
#endif
        >;
    HttpTransport http_{};
    [[nodiscard]] bool http_pending() const noexcept{return http_.index()!=0;}
    [[nodiscard]] bool prepare_http_session(candidate::SessionToken,candidate::NetworkTick now,
        candidate::NetworkTick deadline) noexcept;
    candidate::NetworkTick http_deadline_{};
    candidate::NetworkIdentity session_network_{};
    std::uint64_t session_{},last_operation_{};
    candidate::NetworkTick session_deadline_{};
    bool closed_{};
#ifdef ESP_PLATFORM
    [[nodiscard]] bool begin_tls_raw(std::uint16_t,std::string_view,std::span<unsigned char const>,
        TlsWallTimePort,candidate::SessionToken,candidate::NetworkTick,LanTlsEndpoint,LanTlsTrustPort,
        candidate::NetworkTick absolute_limit=0) noexcept;
#endif
    [[nodiscard]] bool begin_http_raw(OwnedStream&&,std::uint16_t,candidate::SessionToken,
        candidate::NetworkTick,std::string_view) noexcept;
    [[nodiscard]] bool begin_at(candidate::NetworkIdentity,std::uint64_t,candidate::NetworkTick,candidate::NetworkTick) noexcept;
    [[nodiscard]] bool submit_at(candidate::SessionToken,std::span<std::uint8_t const>,candidate::NetworkTick,candidate::NetworkTick) noexcept;
public:
    CandidatePrinter() noexcept=default;
    CandidatePrinter(CandidatePrinter const&)=delete;
    CandidatePrinter& operator=(CandidatePrinter const&)=delete;
    [[nodiscard]] bool select(candidate::NetworkStatusPort,candidate::pa::AdvisoryConfig,
        std::string_view serial={},candidate::SnapmakerProfile=candidate::SnapmakerProfile::unconfirmed) noexcept;
    [[nodiscard]] bool begin(candidate::NetworkIdentity,std::uint64_t session,
        candidate::NetworkTick duration) noexcept;
    // Complete bounded frame supplied by a separate transport owner.
    // No partial delivery, implicit retry or caller-supplied receipt time.
    [[nodiscard]] bool submit(candidate::SessionToken,std::span<std::uint8_t const>,
        candidate::NetworkTick duration) noexcept;
    [[nodiscard]] candidate::NativeAdvisory view() noexcept;
    // Fixed read-only query. An explicit bounded session may carry multiple
    // strictly increasing operations; a fresh implicit session starts at 1.
    // Transfer is nonblocking, local IPv4 qualification only.
    [[nodiscard]] bool begin_http(OwnedStream&&,candidate::SessionToken,candidate::NetworkTick duration,
        std::string_view snapmaker_token={}) noexcept;
    [[nodiscard]] bool begin_http_local(std::uint16_t,candidate::SessionToken,candidate::NetworkTick,
        std::string_view snapmaker_token={}) noexcept;
#ifdef ESP_PLATFORM
    // Immutable CA and trusted wall-time witness outlive the pending
    // operation. Numeric loopback only, no credential or printer command.
    [[nodiscard]] bool begin_tls_local(std::uint16_t,std::string_view,std::span<unsigned char const>,
        TlsWallTimePort,candidate::SessionToken,candidate::NetworkTick duration) noexcept;
    [[nodiscard]] bool restart_periodic(candidate::NetworkIdentity,std::uint64_t,candidate::NetworkTick absolute_deadline) noexcept;
    [[nodiscard]] bool begin_tls_lan(LanTlsEndpoint,std::string_view,std::span<unsigned char const>,
        TlsWallTimePort,LanTlsTrustPort,candidate::SessionToken,candidate::NetworkTick,
        candidate::NetworkTick absolute_limit=0) noexcept;
    static constexpr std::size_t http_storage_bytes=sizeof(HttpTransport);
#endif
    [[nodiscard]] PrinterHttpProgress step_http() noexcept;
    void cancel_http() noexcept;
    void close() noexcept;
};
}
