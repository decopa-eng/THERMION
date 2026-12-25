#include "web_response.hpp"
namespace thm {
WebPreviewPlan plan_web_preview(WebPreviewRequest const& req) noexcept {
    if(req.admission!=WebAdmission::admitted)return WebPreviewPlan{403};
    switch(req.method){
    case WebMethod::get:case WebMethod::head:case WebMethod::unsupported:break;
    default:return WebPreviewPlan{400};
    }
    switch(req.route){
    case WebRoute::missing:return WebPreviewPlan{404};
    case WebRoute::preview:break;
    default:return WebPreviewPlan{400};
    }
    if(req.method==WebMethod::unsupported)return WebPreviewPlan{405};
    auto const asset=select_web_asset(req.encoding_present,req.accept_encoding);
    switch(asset.status){
    case WebAssetStatus::not_acceptable:return WebPreviewPlan{406};
    case WebAssetStatus::available:{
        WebPreviewPlan result{200};
        result.asset_=asset;
        result.send_body_=req.method==WebMethod::get;
        return result;
    }
    default:return WebPreviewPlan{400};
    }
}
}
