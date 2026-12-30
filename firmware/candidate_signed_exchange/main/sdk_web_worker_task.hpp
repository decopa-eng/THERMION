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
    // Published before the launching state; worker reads after acquire.
    std::uint64_t launch_begin_{},launch_cutoff_{};
    std::atomic<std::uint32_t> retirement_free_{UINT32_MAX};
    SdkWebWorkerTask() noexcept=default;
    static void entry(void*) noexcept;
    [[nodiscard]] bool live() const noexcept;
public:
    SdkWebWorkerTask(SdkWebWorkerTask const&)=delete;
    SdkWebWorkerTask& operator=(SdkWebWorkerTask const&)=delete;
    // No selected-runtime registration. Intentional boot-lifetime storage;
    // no restart even after a confirmed resource disposition.
    [[nodiscard]] static SdkWebWorkerTask& instance() noexcept;
    // Qualification-only local grant; not physical or external admission.
    // An invalid/missing/expired startup observation consumes the one shot.
    [[nodiscard]] bool start(bool local_qualification_approved,std::uint64_t cutoff) noexcept;
    // Only a target worker may publish its own retirement scan. The owner
    // never accesses a task handle/stack; Linux returns unavailable.
    [[nodiscard]] std::optional<std::uint32_t> retirement_stack_free_bytes() const noexcept;
    [[nodiscard]] SdkWebWorkerState state() const noexcept;
    [[nodiscard]] std::optional<std::uint64_t> submit(WebWorkerOp op,std::uint64_t scope,
        std::uint64_t now,std::uint64_t cutoff,std::size_t count=0,
        std::span<std::uint8_t const> data={}) noexcept;
    // Exact publication, including terminal diagnostic results. No task
    // handle or worker state admission is implied.
    [[nodiscard]] bool completion_ready(std::uint64_t ticket) const noexcept;
    [[nodiscard]] bool completion_rejected(std::uint64_t ticket) const noexcept;
    [[nodiscard]] bool take(std::uint64_t ticket,std::optional<std::uint64_t> now,
        WebWorkerObservation& out) noexcept;
    void request_stop() noexcept;
    [[nodiscard]] WebWorkerStop stop_state() const noexcept;
};
}
#endif
