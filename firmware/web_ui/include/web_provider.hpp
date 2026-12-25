#pragma once
#include "web_transport.hpp"
#include "web_wire.hpp"
namespace thm {
// Original host-only bridge for a qualified raw fixed-length provider.
// A backend must independently prove scoped nonblocking one-shot writes,
// fresh admission and deadline checks, and real release semantics.
// No ESP-IDF API calls, server registration, scheduling or physical I/O here.
inline constexpr unsigned web_provider_revision=1;
enum class WebRawOutcome : std::uint8_t { accepted, no_progress, uncertain };
struct WebRawWrite {
    WebRawOutcome outcome{WebRawOutcome::uncertain};
    std::size_t bytes{};
};
enum class WebProviderRelease : std::uint8_t { none, confirmed, deferred, failed };
struct WebRawProvider {
    void* context{};
    // Checks current identity, admission and deadline, before and after I/O.
    bool (*valid_now)(void*,WebTransferScope) noexcept{};
    // no_progress requires proof that zero bytes were committed.
    // No borrowed data may be retained beyond this call.
    WebRawWrite (*send)(void*,WebTransferScope,std::span<std::byte const>) noexcept{};
    // Deferred cleanup is not observed release; backend owns final cleanup.
    WebProviderRelease (*release)(void*,WebTransferScope,WebClose) noexcept{};
};
class WebPreviewProvider final {
    enum class Phase : std::uint8_t { unbound, headers, body, faulted, closed };
    WebRawProvider raw_;
    WebTransferScope scope_;
    Phase phase_{Phase::unbound};
    WebProviderRelease release_{WebProviderRelease::none};
    [[nodiscard]] WebBodyWrite transmit(std::span<std::byte const> bytes,bool header) noexcept;
    static WebIo headers(void*,WebTransferScope,WebPreviewPlan const&) noexcept;
    static WebBodyWrite body(void*,WebTransferScope,std::span<std::uint8_t const>) noexcept;
    static bool close(void*,WebTransferScope,WebClose) noexcept;
public:
    explicit WebPreviewProvider(WebRawProvider raw,WebTransferScope scope) noexcept : raw_(raw),scope_(scope) {}
    WebPreviewProvider(WebPreviewProvider const&)=delete;
    WebPreviewProvider& operator=(WebPreviewProvider const&)=delete;
    WebPreviewProvider(WebPreviewProvider&&)=delete;
    WebPreviewProvider& operator=(WebPreviewProvider&&)=delete;
    // Once successfully bound, the bridge and backend must outlive the sole
    // WebPreviewTransport owner. Failed binding acquires no responsibility.
    // The returned port must be passed to that owner immediately and once.
    [[nodiscard]] WebTransportPort bind() noexcept;
    [[nodiscard]] WebProviderRelease release_state() const noexcept {return release_;}
};
}
