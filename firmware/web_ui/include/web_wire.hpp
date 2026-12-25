#pragma once
#include "web_response.hpp"
#include <limits>
namespace thm {
// Pure fixed-length HTTP/1.1 response framing for the static preview.
// No socket, authentication, request parser, provider or header commitment.
// Caller owns the buffer; no dynamic allocation or borrowed request text.
// Output may be uninitialized on entry. A zero result leaves it untouched.
// A nonzero result n initializes every byte of [0,n); no other byte is read
// or written. Callers must consume only that prefix. Output is not NUL terminated.
inline constexpr unsigned web_wire_revision=1;
inline constexpr std::size_t web_wire_header_limit=256;
// Sufficient scratch capacity for every supported plan; proven against
// the encoder's actual literals and full size_t decimal range in web_wire.cpp.
inline constexpr std::size_t web_wire_scratch_capacity=192;
// Exact provider-local capacity: 168 fixed bytes plus full size_t decimal.
// The encoder checks this against its actual literals for all status codes.
inline constexpr std::size_t web_wire_provider_capacity=168U+
    static_cast<std::size_t>(std::numeric_limits<std::size_t>::digits10+1);
static_assert(web_wire_provider_capacity<=web_wire_scratch_capacity);
static_assert(web_wire_scratch_capacity<=web_wire_header_limit);
[[nodiscard]] std::size_t write_web_preview_header(WebPreviewPlan const& plan,
    std::span<char> output) noexcept;
}
