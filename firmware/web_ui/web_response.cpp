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
    auto const status=select_web_asset_status(req.encoding_present,req.accept_encoding);
    switch(status){
    case WebAssetStatus::not_acceptable:return WebPreviewPlan{406};
    case WebAssetStatus::available:{
        WebPreviewPlan result{200};
        result.send_body_=req.method==WebMethod::get;
        return result;
    }
    default:return WebPreviewPlan{400};
    }
}
WebPreviewPlan plan_web_preview_wire(WebAdmission admission,bool complete,
    std::string_view message) noexcept {
    // Admission precedes any parsing, including incomplete requests.
    WebPreviewRequest req{};req.admission=admission;
    const auto reject=[&]() noexcept {
        return plan_web_preview({admission,WebMethod::invalid,WebRoute::invalid,false,{}});
    };
    if(admission!=WebAdmission::admitted||!complete||message.size()>512)return reject();
    const auto take_line=[&](std::string_view& line) noexcept {
        // Scan the bounded message directly. Do not import a new libc
        // search primitive through string_view::find on the target.
        for(std::size_t i=0;i<message.size();++i){
            if(message[i]=='\n')return false;
            if(message[i]!='\r')continue;
            if(i+1>=message.size()||message[i+1]!='\n')return false;
            line={message.data(),i};message.remove_prefix(i+2);return true;
        }
        return false;
    };
    std::string_view line{};
    if(!take_line(line))return reject();
    constexpr std::string_view version=" HTTP/1.1";
    std::size_t space=0;
    while(space<line.size()&&line[space]!=' '){
        const char c=line[space];
        if(space==16||c<'A'||c>'Z')return reject();
        ++space;
    }
    if(space==line.size()||!space||!line.ends_with(version)||
       line.size()<=space+1+version.size())return reject();
    const std::string_view method{line.data(),space};
    req.method=method=="GET"?WebMethod::get:method=="HEAD"?WebMethod::head:WebMethod::unsupported;
    const std::string_view route{line.data()+space+1,line.size()-space-1-version.size()};
    if(route.empty()||route.front()!='/'||route.size()>128)return reject();
    // No decoding, normalization, absolute URI, query, fragment or alias.
    for(char c:route){
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
           c=='/'||c=='-'||c=='_'||c=='.')continue;
        return reject();
    }
    req.route=route=="/"?WebRoute::preview:WebRoute::missing;
    if(!take_line(line)||line!="Host: thermion.local"||!take_line(line))return reject();
    if(!line.empty()){
        constexpr std::string_view field="Accept-Encoding:";
        if(!line.starts_with(field))return reject();
        line.remove_prefix(field.size());
        if(line.size()>256)return reject();
        for(char c:line)if(c!='\t'&&(c<' '||c>'~'))return reject();
        req.encoding_present=true;req.accept_encoding=line;
        if(!take_line(line)||!line.empty())return reject();
    }
    // The exact end of the complete request is mandatory, including on
    // missing/unsupported routes. No Content-Length/Transfer-Encoding.
    if(!message.empty())return reject();
    return plan_web_preview(req);
}
}
