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
bool SdkWebWorkerTask::claim_owner() noexcept {
    // Startup only, not the owner-turn path. Both pinned SDK profiles
    // are single-core and callers are task-context only. Serialize the
    // single claim against another task, never wait on a worker or socket.
#if defined(configNUMBER_OF_CORES)
    static_assert(configNUMBER_OF_CORES==1);
#endif
#if defined(configNUM_CORES)
    static_assert(configNUM_CORES==1);
#endif
    vTaskSuspendAll();
    const bool accepted=!owner_claimed_&&state()==SdkWebWorkerState::dormant;
    if(accepted)owner_claimed_=true;
    (void)xTaskResumeAll();
    return accepted;
}
bool SdkWebWorkerOwnerPort::bind() noexcept {
    const auto current=xTaskGetCurrentTaskHandle();
    if(!current||owner_.load(std::memory_order_acquire)||!task_.claim_owner())return false;
    owner_.store(current,std::memory_order_release);
    return true;
}
bool SdkWebWorkerOwnerPort::owns_current() const noexcept {
    const auto owner=owner_.load(std::memory_order_acquire);
    return owner&&owner==xTaskGetCurrentTaskHandle();
}
SdkWebWorkerState SdkWebWorkerTask::state() const noexcept {
    return state_.load(std::memory_order_acquire);
}
bool SdkWebWorkerTask::live() const noexcept {
    const auto s=state();
    return s==SdkWebWorkerState::launching||s==SdkWebWorkerState::running;
}
bool SdkWebWorkerTask::start(bool approved,std::uint64_t cutoff) noexcept {
    if(state()!=SdkWebWorkerState::dormant)return false;
    // Startup only; not a bounded owner-turn operation.
    const auto now=platform_monotonic_tick();
    if(!approved||!now||*now>=cutoff||uxTaskPriorityGet(nullptr)<=tskIDLE_PRIORITY){
        state_.store(SdkWebWorkerState::start_failed,std::memory_order_release);
        return false;
    }
    launch_begin_=*now;launch_cutoff_=cutoff;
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
    const auto observed=self.state();
    const auto now=platform_monotonic_tick();
    const bool admissible=observed==SdkWebWorkerState::launching&&
        uxTaskPriorityGet(nullptr)==tskIDLE_PRIORITY&&
        platform_within_deadline(now,self.launch_begin_,self.launch_cutoff_);
    if(admissible){
        if(self.channel_.stop_state()==WebWorkerStop::requested){
            // No descriptor or command was admitted while launching.
            const bool released=self.channel_.acknowledge_stop(true);
            self.state_.store(released?SdkWebWorkerState::released:SdkWebWorkerState::quarantined,
                std::memory_order_release);
        }else{
            self.state_.store(SdkWebWorkerState::running,std::memory_order_release);
            {
                WebTcpWorker worker(self.channel_);
                // A finite tick wake is not an SDK/TCPIP latency guarantee.
                // No owner-to-worker handle notification can race deletion.
                while(!worker.turn())vTaskDelay(1);
            }
#if !defined(CONFIG_IDF_TARGET_LINUX)
            // Worker self-scan only, after descriptors are disposed. This
            // is a minimum untouched-byte observation to this point, not a
            // complete task/call-chain/SDK bound or a heap observation.
            const auto free_min=uxTaskGetStackHighWaterMark(nullptr);
            if(free_min<=worker_stack_bytes)
                self.retirement_free_.store(static_cast<std::uint32_t>(free_min),std::memory_order_release);
#endif
            const auto released=self.channel_.stop_state()==WebWorkerStop::released;
            self.state_.store(released?SdkWebWorkerState::released:SdkWebWorkerState::quarantined,
                std::memory_order_release);
        }
    }else self.state_.store(SdkWebWorkerState::quarantined,std::memory_order_release);
    // Resource disposition is NOT a claim that the scheduler has reaped
    // this task or reclaimed its stack/TCB. The channel is never reused.
    vTaskDelete(nullptr);
}
std::optional<std::uint64_t> SdkWebWorkerTask::submit(WebWorkerOp op,std::uint64_t scope,
    std::uint64_t now,std::uint64_t cutoff,std::size_t count,std::span<std::uint8_t const> data) noexcept {
    if(state()!=SdkWebWorkerState::running)return {};
    return channel_.submit(op,scope,now,cutoff,count,data);
}
bool SdkWebWorkerTask::completion_ready(std::uint64_t ticket) const noexcept {
    return channel_.completion_ready(ticket);
}
bool SdkWebWorkerTask::completion_rejected(std::uint64_t ticket) const noexcept {
    return channel_.completion_rejected(ticket);
}
bool SdkWebWorkerTask::take(std::uint64_t ticket,std::optional<std::uint64_t> now,
    WebWorkerObservation& out) noexcept {
    return channel_.take(ticket,now,out);
}
void SdkWebWorkerTask::request_stop() noexcept {
    // STOP before creation is an irreversible refusal, not a fictitious
    // worker release. During launch the worker owns final disposition.
    if(state()==SdkWebWorkerState::dormant){
        state_.store(SdkWebWorkerState::start_failed,std::memory_order_release);
        return;
    }
    if(live())channel_.request_stop();
}
WebWorkerStop SdkWebWorkerTask::stop_state() const noexcept {
    const auto s=state();
    if(s==SdkWebWorkerState::dormant||s==SdkWebWorkerState::start_failed||
       s==SdkWebWorkerState::quarantined)return WebWorkerStop::uncertain;
    return channel_.stop_state();
}
std::optional<std::uint32_t> SdkWebWorkerTask::retirement_stack_free_bytes() const noexcept {
    const auto s=state();
    if(s!=SdkWebWorkerState::released&&s!=SdkWebWorkerState::quarantined)return {};
    const auto value=retirement_free_.load(std::memory_order_acquire);
    return value==UINT32_MAX?std::nullopt:std::optional<std::uint32_t>{value};
}
}
#endif
