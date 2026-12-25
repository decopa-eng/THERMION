#pragma once
#include "printer_observation.hpp"
#include <string_view>

namespace thm::printer_mock {
inline constexpr std::uint32_t prusalink_mapping_revision=1;
// Predecoded GET /api/v1/job only. No HTTP or JSON parser, no credentials.
// Current-job ID is an opaque signed integer supplied by the API; it is not
// the observation sequence. Required progress/time fields are outside scope.
struct PrusaJobFields {
    std::optional<std::int64_t> id{};
    InputKind state_kind{};
    std::optional<std::string_view> state{};
};
struct PrusaJobResponse {
    std::uint16_t status{};
    bool body_present{};
    std::optional<PrusaJobFields> job{};
    std::uint64_t sequence{},observed_at{};
};
enum class PrusaResult : std::uint8_t {
    unavailable, malformed, job_observed, no_current_job
};
struct PrusaObservation {
    PrusaResult result{};
    std::optional<std::int64_t> job_id{};
    Patch patch{};
};
// For unavailable/malformed, an external owner must retire/invalidate the
// observation session, not apply the empty patch as a successful update.
// No chamber field is populated from this endpoint.
[[nodiscard]] PrusaObservation map_prusalink(PrusaJobResponse const&) noexcept;
}
