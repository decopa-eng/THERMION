#pragma once
// Native Linux qualification only; not an SDK or firmware interface.
#include "platform_clock.hpp"
#include <cstddef>
namespace thm::qualification::native_test {
enum class SocketBoundary : unsigned char { receive, connect_poll, transmit, write_shutdown, descriptor_close, accept_result, socket_create, worker_transmit };
struct SocketBoundaryProbe {
    SocketBoundary boundary;
    int fd; // exact receive descriptor; captured poll descriptor for scoped connect
    candidate::NetworkTick deadline;
    bool late;
    unsigned calls{},send_calls{},shutdown_calls{};
    std::ptrdiff_t result{};
    int error{};
    std::optional<candidate::NetworkTick> before{},after{};
};
class SocketBoundaryScope final {
public:
    explicit SocketBoundaryScope(SocketBoundaryProbe&) noexcept;
    ~SocketBoundaryScope();
    SocketBoundaryScope(SocketBoundaryScope const&)=delete;
    SocketBoundaryScope& operator=(SocketBoundaryScope const&)=delete;
};
}
