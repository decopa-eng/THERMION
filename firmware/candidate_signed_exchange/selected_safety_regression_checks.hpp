#pragma once
#include "selected_runtime.hpp"

namespace thm::qualification::selected_safety_regression {
// Test-only observations of the existing non-actuating selected root.
// A denial witness is not a qualified output observation or a permit.
enum class Phase { missing, observed_mock, invalidated, retired };

template<class Check>
void inspect(SelectedRuntimeRoot const& root, Phase phase, Check check) {
    using S = SelectedStatus;
    const auto state = selected_status(root);
    const auto preview = selected_web_preview_size(root);
    switch (phase) {
    case Phase::missing:
        check(root.owner_available() && root.inhibited() && root.providers_unavailable(),
              "S12 missing: unqualified providers and logical STOP");
        check(state == S::unavailable && !preview, "S12 missing: no current representation");
        check(!root.thermal_denial_seen() && !root.thermal_denial_observed(),
              "S12 missing: defaults are not a denial witness");
        break;
    case Phase::observed_mock:
        check(root.owner_available() && root.inhibited() && root.providers_unavailable(),
              "S12 observed: no operational admission");
        check(root.thermal_denial_seen() && root.thermal_denial_observed(),
              "S12 observed: existing full mock denial predicate");
        check(state == S::mock_denial_observed && preview.has_value(),
              "S12 observed: static fixture only");
        break;
    case Phase::invalidated:
        check(root.owner_available() && root.inhibited() && root.providers_unavailable(),
              "S12 invalidated: logical STOP retained, no rearm");
        check(root.thermal_denial_seen() && !root.thermal_denial_observed(),
              "S12 invalidated: provenance is not current evidence");
        check(state == S::stale && !preview, "S12 invalidated: no static preview replay");
        break;
    case Phase::retired:
        check(!root.owner_available() && state == S::owner_invalid,
              "S12 retired: no owner or report eligibility");
        check(!root.thermal_denial_observed() && !preview,
              "S12 retired: no denial or preview witness");
        check(!selected_status_report(state), "S12 retired: no report token");
        break;
    }
}
}
