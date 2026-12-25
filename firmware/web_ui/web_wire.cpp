#include "web_wire.hpp"
#include <array>
#include <cstring>
#include <limits>
namespace thm {
namespace {
constexpr std::string_view length_prefix="Content-Length: ";
constexpr std::string_view newline="\r\n";
constexpr std::string_view representation_fields="Content-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\n";
constexpr std::string_view cache_field="Cache-Control: no-store\r\n";
constexpr std::string_view vary_field="Vary: Accept-Encoding\r\n";
constexpr std::string_view allow_field="Allow: GET, HEAD\r\n";
constexpr std::string_view close_field="Connection: close\r\n\r\n";
constexpr std::string_view status_line(unsigned status) noexcept {
    switch(status){
    case 200:return "HTTP/1.1 200 OK\r\n";
    case 400:return "HTTP/1.1 400 Bad Request\r\n";
    case 403:return "HTTP/1.1 403 Forbidden\r\n";
    case 404:return "HTTP/1.1 404 Not Found\r\n";
    case 405:return "HTTP/1.1 405 Method Not Allowed\r\n";
    case 406:return "HTTP/1.1 406 Not Acceptable\r\n";
    default:return {};
    }
}
// Bound each supported status independently. Content-Length is zero for
// every rejection; representation fields and Allow are mutually exclusive.
constexpr std::size_t header_bound(unsigned code) noexcept {
    auto const success=code==200;
    return status_line(code).size()+length_prefix.size()+
        (success?static_cast<std::size_t>(std::numeric_limits<std::size_t>::digits10+1):1U)+
        newline.size()+(success?representation_fields.size():0U)+cache_field.size()+
        (success||code==406?vary_field.size():0U)+(code==405?allow_field.size():0U)+close_field.size();
}
static_assert(header_bound(200)==web_wire_provider_capacity&&
              header_bound(400)<=web_wire_provider_capacity&&
              header_bound(403)<=web_wire_provider_capacity&&
              header_bound(404)<=web_wire_provider_capacity&&
              header_bound(405)<=web_wire_provider_capacity&&
              header_bound(406)<=web_wire_provider_capacity);
// All parts are fixed bounded strings, except the bounded decimal length.
// Capacity is proven once before this helper is called.
void append(char*& dest,std::string_view part) noexcept {
    if(part.empty())return;
    std::memcpy(dest,part.data(),part.size());
    dest+=part.size();
}
}
std::size_t write_web_preview_header(WebPreviewPlan const& plan,std::span<char> output) noexcept {
    auto const code=plan.status();
    auto const status=status_line(code);
    if(status.empty())return 0;
    auto const length=plan.content_length();
    // Validate the same immutable planner metadata as the previous encoder.
    // Emit only fixed literals; no request-controlled header interpolation.
    bool const success=code==200;
    bool const vary=success||code==406;
    bool const allow=code==405;
    if(success){
        if(!length||plan.content_type()!="text/html; charset=utf-8"||
           plan.content_encoding()!="gzip"||!plan.allow().empty())return 0;
    }else if(length||plan.send_body()||!plan.content_type().empty()||
             !plan.content_encoding().empty()||
             plan.allow()!=(allow?"GET, HEAD":""))return 0;
    if(plan.vary()!=(vary?"Accept-Encoding":"")||plan.cache_control()!="no-store")return 0;
    std::array<char,std::numeric_limits<std::size_t>::digits10+1> digits{};
    auto n=length;
    std::size_t pos=digits.size();
    do{digits[--pos]=static_cast<char>('0'+n%10);n/=10;}while(n);
    std::string_view const decimal{digits.data()+pos,digits.size()-pos};
    // The status-specific worst case is statically bounded above.
    auto const total=status.size()+length_prefix.size()+decimal.size()+newline.size()+
        (success?representation_fields.size():0U)+cache_field.size()+
        (vary?vary_field.size():0U)+(allow?allow_field.size():0U)+close_field.size();
    if(total>web_wire_scratch_capacity||output.size()<total)return 0;
    auto dest=output.data();
    append(dest,status);append(dest,length_prefix);append(dest,decimal);append(dest,newline);
    if(success)append(dest,representation_fields);
    append(dest,cache_field);
    if(vary)append(dest,vary_field);
    if(allow)append(dest,allow_field);
    append(dest,close_field);
    return total;
}
}
