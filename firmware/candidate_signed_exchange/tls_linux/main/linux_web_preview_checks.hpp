#pragma once
namespace thm::qualification {
// Executed by the isolated SDK Linux fixture only, not the target image.
class SelectedRuntimeRoot;
[[nodiscard]] unsigned linux_web_preview_checks(SelectedRuntimeRoot&) noexcept;
}
