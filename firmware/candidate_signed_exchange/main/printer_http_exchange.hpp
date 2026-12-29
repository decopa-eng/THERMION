#pragma once
#include "local_stream.hpp"
#include "thm/loopback_http_get.hpp"
#include <variant>
namespace thm::qualification {
enum class PrinterHttpProgress : std::uint8_t { refused, pending, delivered };
// One bounded read-only IPv4 loopback exchange. Caller transfers exclusive
// socket ownership or requests a single explicit loopback connection.
// No DNS, external hosts or commands. Nonblocking connect confirmation
// and partial I/O share one absolute deadline. No automatic retry.
class PrinterHttpExchange final {
    friend class CandidatePrinter;
    candidate::NetworkStatusPort network_;
    // The connecting and connected phases are mutually exclusive.
    // Keep exactly one owner in place, with no extra heap or descriptor alias.
    using Transport=std::variant<std::monostate,OwnedStream,LoopbackConnector>;
    struct PreviousTransportStorage {
        std::optional<OwnedStream> stream;
        std::optional<LoopbackConnector> connector;
    };
    static_assert(sizeof(Transport)<sizeof(PreviousTransportStorage));
    Transport transport_{};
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
    [[nodiscard]] bool refresh_clock() noexcept;
    [[nodiscard]] bool live(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_path(OwnedStream&&,std::string_view,candidate::SessionToken,
        candidate::NetworkTick,std::optional<candidate::NetworkTick>,std::uint16_t local_port=0) noexcept;
public:
    explicit PrinterHttpExchange(candidate::NetworkStatusPort network) noexcept:network_(network){}
    // Compile-time same-ABI storage evidence, not runtime RAM measurement.
    static constexpr std::size_t transport_storage_bytes=sizeof(Transport);
    static constexpr std::size_t previous_transport_storage_bytes=sizeof(PreviousTransportStorage);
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
    // Explicit local port, fixed credential-free query only.
    [[nodiscard]] bool begin_local(std::uint16_t,candidate::ReadOnlyQuery,candidate::SessionToken,
        candidate::NetworkTick deadline,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_snapmaker(OwnedStream&&,std::string_view confirmed_token,candidate::SessionToken,
        candidate::NetworkTick deadline,std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] PrinterHttpProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<candidate::SessionPayload> take(std::optional<candidate::NetworkTick>) noexcept;
    // Single caller-owned result; unchanged on refusal, consumed on success.
    [[nodiscard]] bool take_into(candidate::SessionPayload&,std::optional<candidate::NetworkTick>) noexcept;
    void cancel() noexcept;
};
}
