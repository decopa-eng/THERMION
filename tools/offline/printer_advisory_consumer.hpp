#pragma once
#include "printer_advisory_pipeline.hpp"

namespace thm::offline {
// Read-only, tools-only advisory projection. Never grants a mode, output,
// command, or safety permission. Historical copies are not live leases.
namespace advisory_consumer_detail {
template<class T>
[[nodiscard]] constexpr AdvisoryPatch<T> confirmed_field(
    AdvisoryPatch<T> const& cached,AdvisoryPatch<T> const& live,
    Tick captured,Tick now,Tick maximum_age) noexcept {
    if(!cached||!live||cached->observed_at!=live->observed_at||
       cached->value!=live->value||cached->observed_at>captured||
       cached->observed_at>now||now-cached->observed_at>maximum_age)return {};
    return cached;
}
}
// The actual composed owner is read once at the evaluation tick. The expected
// identity and stricter age policy are supplied by the trusted consumer.
// Matching fields are returned independently; never substitute a new value
// or turn an omitted field into a known value. Returned copy is valid only
// as an observation at this call, not a future use authorization.
template<std::size_t Capacity>
[[nodiscard]] constexpr PrinterAdvisory recheck_advisory(
    PrinterAdvisoryPipeline<Capacity>& owner,PrinterAdvisory const& cached,
    PrinterSession expected,std::optional<Tick> now,Tick maximum_age) noexcept {
    // Observe the actual owner even when the caller's cached copy is invalid,
    // so malformed inputs cannot conceal clock discontinuity or lease expiry.
    auto const live=owner.view(now);
    if(!now||!maximum_age||!cached.identity||*cached.identity!=expected||
       !cached.evaluated_at||*cached.evaluated_at>*now||
       live.identity!=expected||live.evaluated_at!=now)return {};
    using advisory_consumer_detail::confirmed_field;
    return {expected,now,
        confirmed_field(cached.activity,live.activity,*cached.evaluated_at,*now,maximum_age),
        confirmed_field(cached.progress_permille,live.progress_permille,*cached.evaluated_at,*now,maximum_age),
        confirmed_field(cached.chamber_milli_c,live.chamber_milli_c,*cached.evaluated_at,*now,maximum_age)};
}
}
