#include "sdk_web_worker_task.hpp"
#ifdef ESP_PLATFORM
#include "web_tcp_worker.hpp"
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
namespace thm::qualification {
namespace {
// This is the existing provisional reservation, not a proven stack bound.
// On C3 the task and its allocation domain occupy permanent static storage;
// freeing or reusing either buffer after a late STOP is never permitted.
constexpr std::uint32_t worker_stack_bytes=4096;
#if !defined(CONFIG_IDF_TARGET_LINUX)
static_assert(configSUPPORT_STATIC_ALLOCATION==1);
static_assert(sizeof(StackType_t)==1); // pinned ESP-IDF C3 byte-depth contract
alignas(StackType_t) StackType_t target_worker_stack[worker_stack_bytes/sizeof(StackType_t)]{};
StaticTask_t target_worker_tcb{};
#endif
}
SdkWebWorkerTask& SdkWebWorkerTask::instance() noexcept {
    static SdkWebWorkerTask domain;
    return domain;
}
SdkWebWorkerState SdkWebWorkerTask::state() const noexcept {
    return state_.load(std::memory_order_acquire);
}
bool SdkWebWorkerTask::live() const noexcept {
    const auto s=state();
    return s==SdkWebWorkerState::launching||s==SdkWebWorkerState::running;
}
bool SdkWebWorkerTask::start() noexcept {
    if(state()!=SdkWebWorkerState::dormant)return false;
    // Startup only; not a bounded owner-turn operation.
    if(uxTaskPriorityGet(nullptr)<=tskIDLE_PRIORITY){
        state_.store(SdkWebWorkerState::start_failed,std::memory_order_release);
        return false;
    }
    state_.store(SdkWebWorkerState::launching,std::memory_order_release);
    // ESP-IDF C3 uses a byte-count stack depth. Keep the Linux fixture
    // on its separately qualified host task allocation contract.
    // Neither path retains a task handle or permits storage reuse.
#if defined(CONFIG_IDF_TARGET_LINUX)
    const bool created=xTaskCreate(entry,"thm-web-q",worker_stack_bytes,this,tskIDLE_PRIORITY,nullptr)==pdPASS;
#else
    const bool created=xTaskCreateStatic(entry,"thm-web-q",worker_stack_bytes,this,tskIDLE_PRIORITY,
        target_worker_stack,&target_worker_tcb)!=nullptr;
#endif
    if(!created){
        state_.store(SdkWebWorkerState::start_failed,std::memory_order_release);
        return false;
    }
    return true;
}
void SdkWebWorkerTask::entry(void* opaque) noexcept {
    auto& self=*static_cast<SdkWebWorkerTask*>(opaque);
    if(uxTaskPriorityGet(nullptr)==tskIDLE_PRIORITY){
        self.state_.store(SdkWebWorkerState::running,std::memory_order_release);
        {
            WebTcpWorker worker(self.channel_);
            // A finite tick wake is not an SDK/TCPIP latency guarantee.
            // No owner-to-worker handle notification can race deletion.
            while(!worker.turn())vTaskDelay(1);
        }
        const auto released=self.channel_.stop_state()==WebWorkerStop::released;
        self.state_.store(released?SdkWebWorkerState::released:SdkWebWorkerState::quarantined,
            std::memory_order_release);
    }else self.state_.store(SdkWebWorkerState::quarantined,std::memory_order_release);
    // Resource disposition is NOT a claim that the scheduler has reaped
    // this task or reclaimed its stack/TCB. The channel is never reused.
    vTaskDelete(nullptr);
}
std::optional<std::uint64_t> SdkWebWorkerTask::submit(WebWorkerOp op,std::uint64_t scope,
    std::uint64_t now,std::uint64_t cutoff,std::size_t count,std::span<std::uint8_t const> data) noexcept {
    if(!live())return {};
    return channel_.submit(op,scope,now,cutoff,count,data);
}
bool SdkWebWorkerTask::take(std::uint64_t ticket,std::optional<std::uint64_t> now,
    WebWorkerObservation& out) noexcept {
    return channel_.take(ticket,now,out);
}
void SdkWebWorkerTask::request_stop() noexcept {
    if(live())channel_.request_stop();
}
WebWorkerStop SdkWebWorkerTask::stop_state() const noexcept {
    return channel_.stop_state();
}
}
#endif
