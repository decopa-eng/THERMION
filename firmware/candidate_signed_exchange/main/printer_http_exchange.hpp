#pragma once
#include "owned_loopback_exchange.hpp"
#include "thm/loopback_http_get.hpp"
namespace thm::qualification {
enum class PrinterHttpProgress : std::uint8_t { refused, pending, delivered };
// One bounded read-only IPv4 loopback exchange. Caller transfers exclusive
// socket ownership. No connect, DNS, credentials, external hosts or commands.
// Every step is nonblocking, one socket operation at most. No retries except
// continuing partial I/O on the same socket before the absolute deadline.
class PrinterHttpExchange final {
    candidate::NetworkStatusPort network_;
    std::optional<OwnedStream> stream_{};
    candidate::SessionPayload payload_{};
    std::array<char,192> request_{};
    std::size_t length_{},sent_{};
    candidate::NetworkTick deadline_{},last_{};
    bool attempted_{},complete_{};
#ifdef THERMION_TEST_NVS
    void* test_clock_context_{};
    std::optional<candidate::NetworkTick> (*test_clock_)(void*) noexcept{};
#endif
    [[nodiscard]] std::optional<candidate::NetworkTick> fresh_tick() noexcept;
    [[nodiscard]] bool live(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_path(OwnedStream&&,std::string_view,candidate::SessionToken,
        candidate::NetworkTick,std::optional<candidate::NetworkTick>) noexcept;
public:
    explicit PrinterHttpExchange(candidate::NetworkStatusPort network) noexcept:network_(network){}
#ifdef THERMION_TEST_NVS
    // Deterministic native fault clock. Target always uses platform time.
    PrinterHttpExchange(candidate::NetworkStatusPort network,void* context,
        std::optional<candidate::NetworkTick> (*clock)(void*) noexcept) noexcept:
        network_(network),test_clock_context_(context),test_clock_(clock){}
#endif
    ~PrinterHttpExchange(){cancel();}
    PrinterHttpExchange(PrinterHttpExchange const&)=delete;
    PrinterHttpExchange& operator=(PrinterHttpExchange const&)=delete;
    [[nodiscard]] bool begin(OwnedStream&&,candidate::ReadOnlyQuery,candidate::SessionToken,
        candidate::NetworkTick deadline,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_snapmaker(OwnedStream&&,std::string_view confirmed_token,candidate::SessionToken,
        candidate::NetworkTick deadline,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] PrinterHttpProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<candidate::SessionPayload> take(std::optional<candidate::NetworkTick>) noexcept;
    void cancel() noexcept;
};
}
