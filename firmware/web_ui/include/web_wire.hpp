#pragma once
#include "web_response.hpp"
namespace thm {
// Pure fixed-length HTTP/1.1 response framing for the static preview.
// No socket, authentication, request parser, provider or header commitment.
// Caller owns the buffer; no dynamic allocation or borrowed request text.
// A zero result means no header bytes written. Output is not NUL terminated.
inline constexpr unsigned web_wire_revision=1;
inline constexpr std::size_t web_wire_header_limit=256;
[[nodiscard]] std::size_t write_web_preview_header(WebPreviewPlan const& plan,
    std::span<char> output) noexcept;
}
