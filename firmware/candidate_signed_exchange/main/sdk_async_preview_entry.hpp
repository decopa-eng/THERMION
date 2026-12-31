#pragma once
#include "sdk_async_preview_owner.hpp"
#ifdef ESP_PLATFORM
namespace thm::qualification {
// Shared isolated SDK entry contract, task-context only. The root, loop
// and their owning task must remain alive for the entire boot. No caller
// registration, external grant, raw port, handle, or restart.
extern "C" [[nodiscard]] bool thm_async_target_domain_arm(
    SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop,
    bool local,std::uint64_t start,std::uint64_t cutoff) noexcept;
extern "C" [[nodiscard]] SdkAsyncPreviewTurnResult thm_async_target_domain_turn(
    bool (*local)() noexcept) noexcept;
extern "C" [[nodiscard]] bool thm_async_target_domain_diagnostic(
    SdkAsyncPreviewTerminalDiagnostic& out) noexcept;
extern "C" [[nodiscard]] SdkAsyncTerminalPresentation thm_async_target_domain_present() noexcept;
}
#endif
