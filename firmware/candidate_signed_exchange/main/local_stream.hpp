#pragma once
#include "thm/network_status.hpp"
namespace thm::qualification {
// Sole ownership of a descriptor transferred by the caller. The caller
// must relinquish all aliases; no descriptor escapes after transfer.
class OwnedStream final {
    friend class OwnedLoopbackExchange;
    friend class LoopbackListener;
    friend class ChallengeTcp;
    friend class LoopbackConnector;
    friend class ChallengeListener;
    friend class PrinterHttpExchange;
    int fd_{-1};
    void reset() noexcept;
public:
    explicit OwnedStream(int fd=-1) noexcept:fd_(fd){}
    ~OwnedStream(){reset();}
    OwnedStream(OwnedStream const&)=delete;
    OwnedStream& operator=(OwnedStream const&)=delete;
    OwnedStream(OwnedStream&& other) noexcept:fd_(other.fd_){other.fd_=-1;}
    OwnedStream& operator=(OwnedStream&&)=delete;
    [[nodiscard]] bool valid() const noexcept{return fd_>=0;}
};
// One local connection attempt, no DNS, external address, retry or identity
// inference. Caller supplies a trusted local listener port and monotonic
// local deadline. Only a confirmed connected descriptor can transfer out.
enum class LoopbackConnectProgress : std::uint8_t { pending, connected, refused };
class LoopbackConnector final {
    friend class ChallengeTcp;
    OwnedStream stream_{};
    std::optional<candidate::NetworkTick> last_{};
    candidate::NetworkTick deadline_{};
    std::uint16_t port_{};
    bool started_{},connected_{},terminal_{};
    // Revalidate the original cutoff without another readiness probe.
    [[nodiscard]] bool observe(std::optional<candidate::NetworkTick>) noexcept;
public:
    LoopbackConnector() noexcept=default;
    LoopbackConnector(LoopbackConnector const&)=delete;
    LoopbackConnector& operator=(LoopbackConnector const&)=delete;
    [[nodiscard]] bool begin(std::uint16_t port,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick> now) noexcept;
    [[nodiscard]] LoopbackConnectProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<OwnedStream> take(std::optional<candidate::NetworkTick>) noexcept;
    void cancel() noexcept;
};
namespace detail {
[[nodiscard]] bool local_stream(int fd) noexcept;
}
}
