#include "sdk_async_preview_owner.hpp"
#ifdef ESP_PLATFORM
// Compile-only target specialization of the same SDK owner used by Linux
// qualification. Deliberately no caller or app_main registration. The
// selected ELF audit requires these probe symbols and both layouts absent.
namespace thm::qualification {
using TargetPreview=AsyncWebPreview<SdkWebWorkerTask>;
using TargetBridge=SdkAsyncPreviewOwner<SelectedRuntimeRoot>;
namespace {
[[gnu::used]] std::array<std::byte,sizeof(TargetPreview)> target_preview_layout{};
[[gnu::used]] std::array<std::byte,sizeof(TargetBridge)> target_bridge_layout{};
}
extern "C" [[gnu::used,gnu::noinline]] bool thm_async_target_arm_probe(
    TargetBridge& bridge,bool approval,std::uint64_t cutoff) noexcept {
    return bridge.arm(approval,cutoff);
}
extern "C" [[gnu::used,gnu::noinline]] SdkAsyncPreviewTurn thm_async_target_turn_probe(
    TargetBridge& bridge,SelectedRuntimeRoot& root,bool approval) noexcept {
    return bridge.turn(approval,[&](char const* report) noexcept {
        return selected_runtime_publish(root,report);
    });
}
}
#endif
