#pragma once
#include "selected_application.hpp"

namespace thm::qualification::application_test {
template<class Check>
void run(Check&& check) {
    using S=SelectedStatus;using P=SelectedLocalPage;using D=SelectedFeatureDisposition;
    const auto eq=[](char const* v,std::string_view expected){return v&&std::string_view(v)==expected;};
    for(auto state:{S::mock_denial_observed,S::unavailable,S::stale}){
        const auto overview=selected_application_view(state);
        check(overview.report==selected_status_report(state)&&
              overview.static_preview==(state==S::mock_denial_observed)&&
              eq(overview.local.page,"overview")&&eq(overview.local.first,local_thermal_field(state)),
              "application shared overview/status/preview state");
        const auto identity=selected_application_view(state,P::identity);
        check(identity.report==overview.report&&eq(identity.local.first,"product=THERMION")&&
              eq(identity.local.second,"device=unknown")&&eq(identity.local.third,"firmware=unknown"),
              "application identity: no physical identity invented");
        const auto diagnostic=selected_application_view(state,P::diagnostics);
        check(diagnostic.report==overview.report&&eq(diagnostic.local.first,local_thermal_field(state))&&
              eq(diagnostic.local.second,"temperature=unavailable")&&
              eq(diagnostic.local.fourth,"transport=unavailable"),"application diagnostic unavailable semantics");
        const auto settings=selected_application_view(state,P::settings);
        check(settings.report==overview.report&&eq(settings.local.first,"preferences=unavailable")&&
              eq(settings.local.second,"display_preference=unknown")&&eq(settings.local.fourth,"persistence=not_requested"),
              "application has no selected preference provider");
    }
    for(auto state:{S::owner_invalid,S::provider_invalid,static_cast<S>(255)}){
        const auto rejected=selected_application_view(state);
        check(!rejected.report&&!rejected.local.page&&!rejected.static_preview,"invalid application status refused");
    }
    const auto bad=selected_application_view(S::mock_denial_observed,static_cast<P>(255));
    check(!bad.report&&!bad.local.page&&!bad.static_preview,"invalid application page refused");
    unsigned selected=0,conditional=0,omitted=0,gated=0,required=0;
    for(auto const& f:selected_application_features){
        if(f.required)++required;
        switch(f.disposition){
        case D::selected:++selected;break;
        case D::conditional:++conditional;break;
        case D::omitted:++omitted;break;
        case D::gated:++gated;break;
        }
    }
    check(selected==6&&conditional==2&&omitted==1&&gated==4&&required==7,"feature manifest categories");
    const auto find=[](std::string_view id,D disposition,std::string_view surface){
        for(auto const& f:selected_application_features)
            if(f.id==id)return f.disposition==disposition&&f.surface==surface;
        return false;
    };
    check(find("embedded_web",D::selected,"static_asset_fixture_browser"),"asset not a listener");
    check(find("preferences",D::conditional,"unavailable_mock_fixture_only"),"preference fixture excluded as provider");
    check(find("printer_advisory",D::conditional,"unconfigured_no_selected_provider"),"advisory not selected");
    check(find("external_transport",D::gated,"unavailable_no_listener_or_credentials"),"transport gate");
    check(find("device_control",D::gated,"not_admitted")&&find("flash_ota",D::gated,"not_admitted"),"operational gates");
    check(find("usb_flasher",D::omitted,"out_of_scope"),"excluded flasher");
}
}
