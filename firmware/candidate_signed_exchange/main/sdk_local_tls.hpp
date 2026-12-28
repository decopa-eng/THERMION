#pragma once
#ifdef ESP_PLATFORM
#include "platform_clock.hpp"
#include "thm/read_only_query.hpp"
#include "thm/network_session.hpp"
#include "esp_tls.h"
#include <array>
#include <span>
#include <string_view>
#include <ctime>
namespace thm::qualification {
// Independently established certificate-time authority, not ordinary
// network reachability or a caller-set boolean. Borrowed for owner lifetime.
// Return current trusted Unix seconds; absent/revoked authority denies TLS.
// No time synchronization or network requests in this callback.
struct TlsWallTimePort {
    void* context{};
    std::optional<std::time_t> (*read)(void*) noexcept{};
};
// IPv4 values use host-order numeric notation (192.168.1.2 = 0xc0a80102).
// Only explicitly admitted RFC1918 unicast addresses, no discovery/DNS.
struct LanTlsEndpoint {
    std::uint32_t peer{},source{};
    std::uint16_t port{};
    constexpr bool operator==(LanTlsEndpoint const&) const noexcept=default;
};
[[nodiscard]] constexpr bool private_lan_ipv4(std::uint32_t ip) noexcept {
    return ((ip>>24)==10||(ip>>20)==0xac1||(ip>>16)==0xc0a8)&&
           (ip&255)!=0&&(ip&255)!=255;
}
[[nodiscard]] constexpr bool valid_lan_endpoint(LanTlsEndpoint e) noexcept {
    return e.port&&private_lan_ipv4(e.peer)&&private_lan_ipv4(e.source);
}
struct LanTlsAdmission {
    LanTlsEndpoint endpoint{};
    candidate::SessionToken token{};
    candidate::ReadOnlyQuery query{};
    std::string_view expected_name{};
    std::array<unsigned char,32> ca_sha256{};
    candidate::NetworkTick deadline{};
};
// Construction-bound local authority must authenticate this exact tuple
// and revalidate its lease on every call. No caller-supplied allow flag
// alone, discovery, TOFU or network-derived trust. Borrowed, serialized.
struct LanTlsTrustPort {
    void* context{};
    bool (*check)(void*,LanTlsAdmission const&,candidate::NetworkTick) noexcept{};
    [[nodiscard]] constexpr bool configured() const noexcept{return context&&check;}
};
enum class SdkTlsProgress : std::uint8_t { refused, pending, verified };
enum class SdkTlsQueryProgress : std::uint8_t { refused, pending, delivered };
// One isolated SDK TLS client handshake. Actual SDK certificate chain,
// name and validity checks; never exports a socket, credential or raw
// TLS handle. Loopback or explicitly admitted private IPv4 endpoint;
// one credential-free fixed status query, no command or arbitrary payload.
// The trusted CA DER is immutable and must outlive the owner. Its source
// is explicitly supplied by local qualification, not discovery or TOFU.
// Serialized, non-reentrant caller. No reconnect or insecure fallback.
class SdkLocalTls final {
    candidate::NetworkStatusPort network_;
    TlsWallTimePort wall_;
    esp_tls_cfg_t config_{};
    esp_tls_t* tls_{};
    std::array<char,64> name_{};
    candidate::NetworkIdentity identity_{};
    candidate::NetworkTick last_{},deadline_{};
    std::time_t last_wall_{};
    std::uint16_t port_{};
    LanTlsEndpoint endpoint_{};
    LanTlsTrustPort trust_{};
    std::array<unsigned char,32> ca_sha256_{};
    std::uint32_t certificate_flags_{};
    candidate::SessionPayload response_{};
    std::array<char,224> request_{};
    std::size_t request_size_{},sent_{};
    bool attempted_{},verified_{},busy_{},query_started_{},query_complete_{},status_started_{};
    candidate::ReadOnlyQuery status_query_{};
    [[nodiscard]] bool begin_until(std::uint16_t,std::string_view,std::span<unsigned char const>,
        candidate::NetworkIdentity,candidate::NetworkTick start,candidate::NetworkTick deadline,bool,
        LanTlsEndpoint={},LanTlsTrustPort={},candidate::SessionToken={},candidate::ReadOnlyQuery={}) noexcept;
    [[nodiscard]] bool live() noexcept;
    void retire() noexcept;
public:
    SdkLocalTls(candidate::NetworkStatusPort n,TlsWallTimePort wall) noexcept:network_(n),wall_(wall){}
    ~SdkLocalTls(){retire();}
    SdkLocalTls(SdkLocalTls const&)=delete;
    SdkLocalTls& operator=(SdkLocalTls const&)=delete;
    [[nodiscard]] bool begin(std::uint16_t port,std::string_view expected_name,
        std::span<unsigned char const> trusted_ca_der,candidate::NetworkIdentity,
        candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] SdkTlsProgress step() noexcept;
    // One read-only query on the verified endpoint, same original deadline.
    [[nodiscard]] bool begin_query(candidate::ReadOnlyQuery,candidate::SessionToken) noexcept;
    [[nodiscard]] SdkTlsQueryProgress step_query() noexcept;
    [[nodiscard]] std::optional<candidate::SessionPayload> take_query() noexcept;
    // Single caller-owned result; unchanged on refusal, consumed on success.
    [[nodiscard]] bool take_query_into(candidate::SessionPayload&) noexcept;
    // Combined handshake and fixed status operation, sharing caller's
    // original monotonic deadline. No renewed time budget after handshake.
    [[nodiscard]] bool begin_status_until(std::uint16_t,std::string_view,std::span<unsigned char const>,
        candidate::ReadOnlyQuery,candidate::SessionToken,candidate::NetworkTick start,
        candidate::NetworkTick deadline,bool local_approval) noexcept;
    [[nodiscard]] bool begin_lan_status_until(LanTlsEndpoint,std::string_view,std::span<unsigned char const>,
        LanTlsTrustPort,candidate::ReadOnlyQuery,candidate::SessionToken,candidate::NetworkTick start,
        candidate::NetworkTick deadline,bool local_approval) noexcept;
    [[nodiscard]] SdkTlsQueryProgress step_status() noexcept;
    // Numeric SDK certificate failure flags only; no peer or secret data.
    [[nodiscard]] std::uint32_t certificate_failure_flags() const noexcept{return certificate_flags_;}
    void close() noexcept;
};
}
#endif
