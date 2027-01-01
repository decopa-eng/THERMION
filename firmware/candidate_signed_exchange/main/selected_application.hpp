#pragma once
#include "selected_local_presentation.hpp"
#include "selected_connectivity.hpp"
#include <array>
#include <string_view>

namespace thm::qualification {
// Selected application composition, NOT a product admission or provider grant.
// Required describes a needed software journey; disposition describes what
// this exact unconfigured, non-actuating profile actually includes.
enum class SelectedFeatureDisposition : std::uint8_t { selected, conditional, omitted, gated };
struct SelectedFeature {
    std::string_view id;
    bool required;
    SelectedFeatureDisposition disposition;
    std::string_view surface;
};
inline constexpr std::string_view selected_application_profile="non_actuating_unconfigured";
inline constexpr unsigned selected_application_manifest_schema=1;
inline constexpr unsigned selected_application_status_schema=1;
inline constexpr std::array selected_application_features{
    SelectedFeature{"identity",true,SelectedFeatureDisposition::selected,"profile_only"},
    SelectedFeature{"status",true,SelectedFeatureDisposition::selected,"owner_local_read_only"},
    SelectedFeature{"diagnostics",true,SelectedFeatureDisposition::selected,"console_mock_observation"},
    SelectedFeature{"local_presentation",true,SelectedFeatureDisposition::selected,"console_overview_fixture_navigation"},
    SelectedFeature{"embedded_web",true,SelectedFeatureDisposition::selected,"static_asset_fixture_browser"},
    SelectedFeature{"connectivity_readiness",true,SelectedFeatureDisposition::selected,"unconfigured_read_only"},
    SelectedFeature{"preferences",true,SelectedFeatureDisposition::conditional,"unavailable_mock_fixture_only"},
    SelectedFeature{"printer_advisory",false,SelectedFeatureDisposition::conditional,"unconfigured_no_selected_provider"},
    SelectedFeature{"external_transport",false,SelectedFeatureDisposition::gated,"unavailable_no_listener_or_credentials"},
    SelectedFeature{"physical_input_indicator",false,SelectedFeatureDisposition::gated,"unavailable"},
    SelectedFeature{"device_control",false,SelectedFeatureDisposition::gated,"not_admitted"},
    SelectedFeature{"flash_ota",false,SelectedFeatureDisposition::gated,"not_admitted"},
    SelectedFeature{"usb_flasher",false,SelectedFeatureDisposition::omitted,"out_of_scope"}
};
[[nodiscard]] constexpr char const* feature_disposition_name(SelectedFeatureDisposition d) noexcept {
    switch(d){
    case SelectedFeatureDisposition::selected:return "selected";
    case SelectedFeatureDisposition::conditional:return "conditional";
    case SelectedFeatureDisposition::omitted:return "omitted";
    case SelectedFeatureDisposition::gated:return "gated";
    }
    return nullptr;
}
static_assert([]() constexpr {
    for(std::size_t i=0;i<selected_application_features.size();++i){
        const auto& f=selected_application_features[i];
        if(f.id.empty()||f.surface.empty()||!feature_disposition_name(f.disposition))return false;
        for(std::size_t j=0;j<i;++j)if(selected_application_features[j].id==f.id)return false;
    }
    return true;
}());
// One read-only application projection shares the authoritative selected
// status with both the bounded local screen and the embedded-web metadata.
// No injected preference/provider port, no retained status, no new route,
// and no listener, hardware or control capability is constructed.
struct SelectedApplicationView {
    SelectedLocalScreen local{};
    char const* report{};
    bool static_preview{};
    SelectedConnectivityReadiness connectivity{};
};
[[nodiscard]] inline SelectedApplicationView selected_application_view(
    SelectedStatus state,SelectedLocalPage page=SelectedLocalPage::overview) noexcept {
    const auto report=selected_status_report(state);
    if(!report)return {};
    SelectedLocalPanel panel; // no selected persistence provider
    if(!panel.open(page))return {};
    const auto local=panel.screen(state);
    if(!local.page)return {};
    return {local,report,state==SelectedStatus::mock_denial_observed,selected_connectivity_readiness(state)};
}
}
