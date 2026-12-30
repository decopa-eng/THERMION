#pragma once
#include "web_worker_channel.hpp"
#ifdef ESP_PLATFORM
namespace thm::qualification {
enum class SdkWebWorkerState : std::uint32_t {
    dormant, launching, running, released, quarantined, start_failed
};
// Private boot-lifetime one-shot qualification domain. The owner never
// receives a task handle or descriptor, waits for, deletes or joins the
// worker. An unresolved STOP retains this storage for the rest of the boot.
class SdkWebWorkerTask final {
    WebWorkerChannel channel_{};
    std::atomic<SdkWebWorkerState> state_{SdkWebWorkerState::dormant};
    SdkWebWorkerTask() noexcept=default;
    static void entry(void*) noexcept;
    [[nodiscard]] bool live() const noexcept;
public:
    SdkWebWorkerTask(SdkWebWorkerTask const&)=delete;
    SdkWebWorkerTask& operator=(SdkWebWorkerTask const&)=delete;
    // No selected-runtime registration. Intentional boot-lifetime storage;
    // no restart even after a confirmed resource disposition.
    [[nodiscard]] static SdkWebWorkerTask& instance() noexcept;
    [[nodiscard]] bool start() noexcept;
    [[nodiscard]] SdkWebWorkerState state() const noexcept;
    [[nodiscard]] std::optional<std::uint64_t> submit(WebWorkerOp op,std::uint64_t scope,
        std::uint64_t now,std::uint64_t cutoff,std::size_t count=0,
        std::span<std::uint8_t const> data={}) noexcept;
    [[nodiscard]] bool take(std::uint64_t ticket,std::optional<std::uint64_t> now,
        WebWorkerObservation& out) noexcept;
    void request_stop() noexcept;
    [[nodiscard]] WebWorkerStop stop_state() const noexcept;
};
}
#endif
