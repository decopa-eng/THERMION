#pragma once
#include "web_worker_channel.hpp"
#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
namespace thm::qualification {
enum class SdkWebWorkerState : std::uint32_t {
    dormant, launching, running, released, quarantined, start_failed
};
// Private boot-lifetime one-shot qualification domain. The owner never
// receives a task handle or descriptor, waits for, deletes or joins the
// worker. An unresolved STOP retains this storage for the rest of the boot.
class SdkWebWorkerOwnerPort;
class SdkWebWorkerTask final {
    friend class SdkWebWorkerOwnerPort;
    WebWorkerChannel channel_{};
    std::atomic<SdkWebWorkerState> state_{SdkWebWorkerState::dormant};
    // Published before the launching state; worker reads after acquire.
    std::uint64_t launch_begin_{},launch_cutoff_{};
    std::atomic<std::uint32_t> retirement_free_{UINT32_MAX};
    // Boot-only claim, serialized under the single-core SDK scheduler.
    // Never reset or reassigned, even after worker terminal disposition.
    bool owner_claimed_{};
    [[nodiscard]] bool claim_owner() noexcept;
    SdkWebWorkerTask() noexcept=default;
    static void entry(void*) noexcept;
    [[nodiscard]] bool live() const noexcept;
public:
    SdkWebWorkerTask(SdkWebWorkerTask const&)=delete;
    SdkWebWorkerTask& operator=(SdkWebWorkerTask const&)=delete;
    // No selected-runtime registration. Intentional boot-lifetime storage;
    // no restart even after a confirmed resource disposition.
    [[nodiscard]] static SdkWebWorkerTask& instance() noexcept;
    // Read-only observations for qualification, never worker control.
    [[nodiscard]] std::optional<std::uint32_t> retirement_stack_free_bytes() const noexcept;
    [[nodiscard]] SdkWebWorkerState state() const noexcept;
    [[nodiscard]] WebWorkerStop stop_state() const noexcept;
private:
    // Qualification-only local grant; not physical or external admission.
    // An invalid/missing/expired startup observation consumes the one shot.
    [[nodiscard]] bool start(bool local_qualification_approved,std::uint64_t cutoff) noexcept;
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
};
// Owner-side capability. Constructing or destroying an unbound port is
// inert. Only one port can ever bind to the boot-lifetime task, and only
// its actual owner task can control or consume it. The owner task and
// bound port must outlive the lane; no handle is exported, no rebinding.
class SdkWebWorkerOwnerPort final {
    SdkWebWorkerTask& task_=SdkWebWorkerTask::instance();
    std::atomic<TaskHandle_t> owner_{nullptr};
public:
    SdkWebWorkerOwnerPort() noexcept=default;
    SdkWebWorkerOwnerPort(SdkWebWorkerOwnerPort const&)=delete;
    SdkWebWorkerOwnerPort& operator=(SdkWebWorkerOwnerPort const&)=delete;
    [[nodiscard]] bool bind() noexcept;
    [[nodiscard]] bool owns_current() const noexcept;
    [[nodiscard]] bool start(bool approved,std::uint64_t cutoff) noexcept {
        return owns_current()&&task_.start(approved,cutoff);
    }
    [[nodiscard]] SdkWebWorkerState state() const noexcept {
        return task_.state();
    }
    [[nodiscard]] std::optional<std::uint32_t> retirement_stack_free_bytes() const noexcept {
        return task_.retirement_stack_free_bytes();
    }
    [[nodiscard]] std::optional<std::uint64_t> submit(WebWorkerOp op,std::uint64_t scope,
        std::uint64_t now,std::uint64_t cutoff,std::size_t count=0,
        std::span<std::uint8_t const> data={}) noexcept {
        if(!owns_current())return {};
        return task_.submit(op,scope,now,cutoff,count,data);
    }
    [[nodiscard]] bool completion_ready(std::uint64_t ticket) const noexcept {
        return owns_current()&&task_.completion_ready(ticket);
    }
    [[nodiscard]] bool completion_rejected(std::uint64_t ticket) const noexcept {
        return owns_current()&&task_.completion_rejected(ticket);
    }
    [[nodiscard]] bool take(std::uint64_t ticket,std::optional<std::uint64_t> now,
        WebWorkerObservation& out) noexcept {
        return owns_current()&&task_.take(ticket,now,out);
    }
    void request_stop() noexcept {if(owns_current())task_.request_stop();}
    [[nodiscard]] WebWorkerStop stop_state() const noexcept {
        return owns_current()?task_.stop_state():WebWorkerStop::uncertain;
    }
};
}
#endif
