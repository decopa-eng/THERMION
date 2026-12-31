#include "sdk_async_preview_owner.hpp"
#ifdef ESP_PLATFORM
// Compile-only target specialization of the same SDK owner used by Linux
// qualification. Deliberately no caller or app_main registration. The
// selected ELF audit requires these probe symbols and both layouts absent.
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
namespace {
[[gnu::used]] std::array<std::byte,sizeof(TargetPreview)> target_preview_layout{};
[[gnu::used]] std::array<std::byte,sizeof(TargetBridge)> target_bridge_layout{};
}
extern "C" [[gnu::used,gnu::noipa]] bool thm_async_target_arm_probe(
    TargetBridge& bridge,bool approval,std::uint64_t cutoff) noexcept {
    return bridge.arm(approval,cutoff);
}
extern "C" [[gnu::used,gnu::noipa]] SdkAsyncPreviewTurn thm_async_target_turn_probe(
    TargetBridge& bridge,SelectedRuntimeRoot& root,bool approval) noexcept {
    return bridge.turn(approval,TargetPublisher{root});
}
extern "C" [[gnu::used,gnu::noinline]] bool thm_async_target_domain_arm(
    SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop,
    bool local,std::uint64_t start,std::uint64_t cutoff) noexcept {
    if(!loop.owns_current(root))return false;
    auto& slot=target_domain_slot();
    if(slot)return false;
    slot.emplace(root,loop,start,10000000,3000000,2000000);
    return slot->arm(local,cutoff);
}
extern "C" [[gnu::used,gnu::noinline]] bool thm_async_target_domain_diagnostic(
    SdkAsyncPreviewTerminalDiagnostic& out) noexcept {
    auto& slot=target_domain_slot();
    if(!slot)return false;
    const auto observation=slot->terminal_diagnostic();
    if(!observation)return false;
    out=*observation;
    return true;
}
extern "C" [[gnu::used,gnu::noinline]] SdkAsyncTerminalPresentation thm_async_target_domain_present() noexcept {
    auto& slot=target_domain_slot();
    if(!slot)return SdkAsyncTerminalPresentation::unavailable;
    return slot->present_terminal(sdk_async_terminal_stdout);
}
extern "C" [[gnu::used,gnu::noinline]] SdkAsyncPreviewTurn thm_async_target_domain_turn(
    bool (*local)() noexcept) noexcept {
    auto& slot=target_domain_slot();
    if(!slot||!local)return SdkAsyncPreviewTurn::retired;
    return slot->advance(local,TargetPublisher{slot->root()});
}
}
#endif
