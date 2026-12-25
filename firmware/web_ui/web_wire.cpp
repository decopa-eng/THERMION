#include "web_wire.hpp"
#include <array>
#include <limits>
namespace thm {
namespace {
std::string_view status_line(unsigned status) noexcept {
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
}
std::size_t write_web_preview_header(WebPreviewPlan const& plan,std::span<char> output) noexcept {
    auto const status=status_line(plan.status());
    if(status.empty())return 0;
    auto const length=plan.content_length();
    auto const type=plan.content_type(),encoding=plan.content_encoding();
    auto const vary=plan.vary(),allow=plan.allow();
    // Only immutable planner-owned values; no external header interpolation.
    if(plan.status()==200){
        if(!length||type!="text/html; charset=utf-8"||encoding!="gzip"||
           vary!="Accept-Encoding"||!allow.empty())return 0;
    }else if(length||plan.send_body()||!type.empty()||!encoding.empty()||
             vary!=(plan.status()==406?"Accept-Encoding":"")||
             allow!=(plan.status()==405?"GET, HEAD":""))return 0;
    if(plan.cache_control()!="no-store")return 0;
    std::array<char,std::numeric_limits<std::size_t>::digits10+1> digits{};
    auto n=length;
    std::size_t pos=digits.size();
    do{digits[--pos]=static_cast<char>('0'+n%10);n/=10;}while(n);
    std::string_view const decimal{digits.data()+pos,digits.size()-pos};
    // Fixed array of bounded views. First calculate exact required capacity;
    // only then write, so insufficient capacity never emits a partial header.
    std::string_view const parts[]={
        status,"Content-Length: ",decimal,"\r\n",
        type.empty()?"":"Content-Type: ",type,type.empty()?"":"\r\n",
        encoding.empty()?"":"Content-Encoding: ",encoding,encoding.empty()?"":"\r\n",
        "Cache-Control: no-store\r\n",
        vary.empty()?"":"Vary: ",vary,vary.empty()?"":"\r\n",
        allow.empty()?"":"Allow: ",allow,allow.empty()?"":"\r\n",
        "Connection: close\r\n\r\n"
    };
    std::size_t total=0;
    for(auto part:parts){
        if(part.size()>web_wire_header_limit-total)return 0;
        total+=part.size();
    }
    if(output.size()<total)return 0;
    std::size_t written=0;
    for(auto part:parts)for(char c:part)output[written++]=c;
    return written;
}
}
