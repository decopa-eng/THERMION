#include "sdk_async_preview_entry.hpp"
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
// Shared isolated entry executable on SDK Linux, retained but uncalled on C3.
// No selected app_main registration. Selected ELF excludes all storage and code.
namespace thm::qualification {
using TargetPreview=AsyncWebPreview<SdkWebWorkerOwnerPort>;
using TargetBridge=SdkAsyncPreviewOwner<SelectedRuntimeRoot>;
using TargetDomain=SdkAsyncPreviewDomain<SelectedRuntimeRoot>;
namespace {
// Share a named publisher between the compile-only and retained bridge
// paths. A compiler may merge equivalent template instantiations; none
// of those shared helpers should carry the compile-only wrapper identity.
struct TargetPublisher {
    SelectedRuntimeRoot const& root;
    [[nodiscard]] bool operator()(char const* report) const noexcept {
        return selected_runtime_publish(root,report);
    }
};
// Access only via explicit qualification call. No global constructor,
// registration or call from selected startup. Storage is never rebound.
[[gnu::noinline]] std::optional<TargetDomain>& target_domain_slot() noexcept {
    static std::optional<TargetDomain> slot;
    return slot;
}
}
// Claim and publish separately: foreign callers must never inspect optional
// storage, including while it is being constructed. Claim serializes only
// the boot-time reservation on the pinned single-core task scheduler.
namespace {
constinit std::atomic<TaskHandle_t> target_domain_owner{nullptr};
bool target_domain_claimed{};
[[nodiscard]] bool claim_target_domain() noexcept {
#if defined(configNUMBER_OF_CORES)
    static_assert(configNUMBER_OF_CORES==1);
#endif
#if defined(configNUM_CORES)
    static_assert(configNUM_CORES==1);
#endif
    vTaskSuspendAll();
    const bool accepted=!target_domain_claimed;
    if(accepted)target_domain_claimed=true;
    (void)xTaskResumeAll();
    return accepted;
}
[[nodiscard]] bool owns_target_domain() noexcept {
    const auto owner=target_domain_owner.load(std::memory_order_acquire);
    return owner&&owner==xTaskGetCurrentTaskHandle();
}
}
#if !defined(CONFIG_IDF_TARGET_LINUX)
namespace {
[[gnu::used]] std::array<std::byte,sizeof(TargetPreview)> target_preview_layout{};
[[gnu::used]] std::array<std::byte,sizeof(TargetBridge)> target_bridge_layout{};
}
extern "C" [[gnu::used,gnu::noipa]] bool thm_async_target_arm_probe(
    TargetBridge& bridge,bool approval,std::uint64_t cutoff) noexcept {
    return bridge.arm(approval,cutoff);
}
extern "C" [[gnu::used,gnu::noipa]] SdkAsyncPreviewTurnResult thm_async_target_turn_probe(
    TargetBridge& bridge,SelectedRuntimeRoot& root,bool approval) noexcept {
    return bridge.turn(approval,TargetPublisher{root});
}
#endif
extern "C" [[gnu::used,gnu::noinline]] SelectedStatusDelivery thm_selected_status_request_probe(
    SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop,
    bool local,std::string_view complete_request,std::uint64_t id,SelectedStatusSink sink) noexcept {
    const auto owner=target_domain_owner.load(std::memory_order_acquire);
    if(!owner)return root.local_status_request(loop,local,complete_request,id,sink);
    // Once the isolated domain has claimed its owner, even a separate
    // local root/loop cannot bypass its cleanup or terminal disposition.
    if(owner!=xTaskGetCurrentTaskHandle())return SelectedStatusDelivery::refused;
    auto& slot=target_domain_slot();
    if(!slot)return SelectedStatusDelivery::refused;
    return slot->status_request(root,loop,local,complete_request,id,sink,TargetPublisher{root});
}
extern "C" [[gnu::used,gnu::noinline]] bool thm_async_target_domain_arm(
    SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop,
    bool local,std::uint64_t start,std::uint64_t cutoff) noexcept {
    if(!loop.owns_current(root)||!claim_target_domain())return false;
    auto& slot=target_domain_slot();
    slot.emplace(root,loop,start,10000000,3000000,2000000);
    const bool armed=slot->arm(local,cutoff);
    // A refused startup is also one-shot; publish its diagnostic capability
    // only to the original owner after construction/arm has returned.
    target_domain_owner.store(xTaskGetCurrentTaskHandle(),std::memory_order_release);
    return armed;
}
extern "C" [[gnu::used,gnu::noinline]] bool thm_async_target_domain_diagnostic(
    SdkAsyncPreviewTerminalDiagnostic& out) noexcept {
    if(!owns_target_domain())return false;
    auto& slot=target_domain_slot();
    if(!slot)return false;
    const auto observation=slot->terminal_diagnostic();
    if(!observation)return false;
    out=*observation;
    return true;
}
extern "C" [[gnu::used,gnu::noinline]] SdkAsyncTerminalPresentation thm_async_target_domain_present() noexcept {
    if(!owns_target_domain())return SdkAsyncTerminalPresentation::unavailable;
    auto& slot=target_domain_slot();
    if(!slot)return SdkAsyncTerminalPresentation::unavailable;
    return slot->present_terminal(sdk_async_terminal_stdout);
}
extern "C" [[gnu::used,gnu::noinline]] SdkAsyncPreviewTurnResult thm_async_target_domain_turn(
    bool (*local)() noexcept) noexcept {
    if(!local||!owns_target_domain())return {};
    auto& slot=target_domain_slot();
    if(!slot)return {};
    return slot->advance(local,TargetPublisher{slot->root()});
}
}
#endif
