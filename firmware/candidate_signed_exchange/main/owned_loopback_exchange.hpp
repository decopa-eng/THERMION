#pragma once
#include "signed_http_exchange.hpp"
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
// Qualification-only local IPv4 TCP exchange. No listener, remote peer,
// TLS, real network authority or physical output. Serialized use only.
// Every accepted transfer is closed on failure, completion, cancel or
// destruction. Rejected concurrent transfers remain with the caller.
class OwnedLoopbackExchange final {
    SignedHttpExchange exchange_;
    OwnedStream stream_{};
    bool busy_{};
public:
    OwnedLoopbackExchange(candidate::NetworkStatusPort,candidate::CredentialPort,
        candidate::ApiStatusPort,thm::MockModes&,candidate::NetworkTick ttl) noexcept;
    ~OwnedLoopbackExchange();
    OwnedLoopbackExchange(OwnedLoopbackExchange const&)=delete;
    OwnedLoopbackExchange& operator=(OwnedLoopbackExchange const&)=delete;
    [[nodiscard]] bool begin(OwnedStream&&,candidate::SessionToken,candidate::NetworkTick,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ExchangeProgress step(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool cancel() noexcept;
};
}
