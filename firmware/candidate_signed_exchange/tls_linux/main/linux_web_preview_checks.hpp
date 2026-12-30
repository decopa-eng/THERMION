#pragma once
#include "linux_web_preview.hpp"
namespace thm::qualification {
// Executed by the isolated SDK Linux fixture only, not the target image.
class SelectedRuntimeRoot;
[[nodiscard]] unsigned linux_web_preview_checks(SelectedRuntimeRoot&) noexcept;
// Fixture only: trusted local signals are posted by the test driver, never
// inferred from a network peer. The actual SDK adapter implements this port.
enum class LinuxPreviewOwnerSignal : std::uint8_t { work, stop, input_loss, invalid };
struct LinuxPreviewOwnerSignalPort {
    void* context{};
    bool (*post)(void*,LinuxPreviewOwnerSignal) noexcept{};
};
[[nodiscard]] unsigned linux_web_preview_owner_checks(SelectedRuntimeRoot&,LinuxPreviewOwnerPort,
    LinuxPreviewOwnerSignalPort,LinuxPreviewOwnerSignal terminal,bool normal) noexcept;
}
