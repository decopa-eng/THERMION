#pragma once
#include "web_response.hpp"
#include <optional>
namespace thm::qualification {
inline constexpr std::size_t web_preview_request_limit=256;
// Prefix viability for the same canonical grammar. An impossible prefix
// cannot become valid at EOF, so release it immediately. A complete valid
// prefix is NOT permission to bind a response: EOF and exact plan still
// remain mandatory. One scan over at most request_limit bytes per read.
inline bool request_prefix_valid(std::string_view wire,std::size_t remaining) noexcept {
    constexpr std::string_view get="GET / HTTP/1.1\r\nHost: thermion.local\r\n";
    constexpr std::string_view head="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n";
    constexpr std::string_view empty="\r\n";
    constexpr std::string_view encoding="Accept-Encoding: ";
    constexpr std::string_view suffix="\r\n\r\n";
    // A prefix needs room for at least the remaining fixed syntax. This
    // is a lower bound, not authority to respond or a negotiation result.
    if(get.starts_with(wire))return remaining>=get.size()-wire.size()+empty.size();
    if(head.starts_with(wire))return remaining>=head.size()-wire.size()+empty.size();
    if(wire.starts_with(get))wire.remove_prefix(get.size());
    else if(wire.starts_with(head))wire.remove_prefix(head.size());
    else return false;
    if(empty.starts_with(wire))return remaining>=empty.size()-wire.size();
    if(encoding.starts_with(wire))return remaining>=encoding.size()-wire.size()+suffix.size();
    if(!wire.starts_with(encoding))return false;
    wire.remove_prefix(encoding.size());
    for(std::size_t n=0;n<wire.size();++n){
        const auto ch=static_cast<unsigned char>(wire[n]);
        if(ch=='\r'){
            const auto tail=wire.substr(n);
            return suffix.starts_with(tail)&&remaining>=suffix.size()-tail.size();
        }
        if(ch<0x20||ch>0x7e)return false;
    }
    return remaining>=suffix.size();
}
// Strict qualification profile, not a general HTTP parser. The entire
// EOF-framed envelope must match; no extra headers, body or pipelining.
inline std::optional<WebPreviewPlan> request_plan(std::string_view wire) noexcept {
    WebMethod method=WebMethod::invalid;
    if(wire.starts_with("GET ")){method=WebMethod::get;wire.remove_prefix(4);}
    else if(wire.starts_with("HEAD ")){method=WebMethod::head;wire.remove_prefix(5);}
    else return {};
    constexpr std::string_view prefix="/ HTTP/1.1\r\nHost: thermion.local\r\n";
    if(!wire.starts_with(prefix))return {};
    wire.remove_prefix(prefix.size());
    if(wire=="\r\n")
        return plan_web_preview({WebAdmission::admitted,method,WebRoute::preview,false,{}});
    constexpr std::string_view encoding="Accept-Encoding: ";
    if(!wire.starts_with(encoding)||!wire.ends_with("\r\n\r\n"))return {};
    wire.remove_prefix(encoding.size());wire.remove_suffix(4);
    // No control characters, obs-fold, extra lines or injected headers.
    for(char ch:wire)if(static_cast<unsigned char>(ch)<0x20||static_cast<unsigned char>(ch)>0x7e)return {};
    return plan_web_preview({WebAdmission::admitted,method,WebRoute::preview,true,wire});
}
}
