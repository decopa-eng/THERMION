#pragma once
#include "web_worker_channel.hpp"
#include "platform_clock.hpp"

namespace thm::qualification {
// Qualification backend only. Construct, turn and destroy on the sole
// worker context, never on the safety/application owner. The owner sees
// only the channel and ephemeral port/scope, never a numeric descriptor.
// No task creation, selected registration, external address or HTTP
// admission. SDK calls here may wait indefinitely on TCPIP dispatch.
class WebTcpWorker final {
    WebWorkerChannel& channel_;
    int listener_{-1},peer_{-1};
    std::uint16_t port_{};
    std::uint64_t scope_{},high_water_{};
    std::optional<std::uint64_t> last_{};
    bool opened_{},retired_{},release_known_{true};
    [[nodiscard]] bool live(WebWorkerCommand const&) noexcept;
    [[nodiscard]] bool close_one(int&) noexcept;
    void retire() noexcept;
    [[nodiscard]] WebWorkerResult execute(WebWorkerCommand const&) noexcept;
public:
    explicit WebTcpWorker(WebWorkerChannel& channel) noexcept:channel_(channel){}
    ~WebTcpWorker() noexcept;
    WebTcpWorker(WebTcpWorker const&)=delete;
    WebTcpWorker& operator=(WebTcpWorker const&)=delete;
    WebTcpWorker(WebTcpWorker&&)=delete;
    WebTcpWorker& operator=(WebTcpWorker&&)=delete;
    // One claimed command, then an optional terminal cleanup. Return true
    // only for a terminal worker; channel STOP state separately distinguishes
    // confirmed descriptor release from uncertainty. Destroy only after
    // quiescence; an owner must never join or destroy a stalled worker.
    [[nodiscard]] bool turn() noexcept;
};
}
