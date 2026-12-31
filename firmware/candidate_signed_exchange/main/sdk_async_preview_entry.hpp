#pragma once
#include "sdk_async_preview_owner.hpp"
#ifdef ESP_PLATFORM
namespace thm::qualification {
// Shared isolated SDK entry contract, task-context only. The root, loop
// and their owning task must remain alive for the entire boot. No caller
// registration, external grant, raw port, handle, or restart.
// Retained qualification-only local status entry. SDK Linux executes this
// same function; C3 links it separately but never registers or calls it.
// Standalone owner-local quiet turns are usable only before domain claim;
// a claimed domain enforces exact ownership, released cleanup and a fresh
// priority dispatch. No new task, listener, network buffer, or authority.
extern "C" [[nodiscard]] SelectedStatusDelivery thm_selected_status_request_probe(
    SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop,
    bool local,std::string_view complete_request,std::uint64_t id,SelectedStatusSink sink) noexcept;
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
