#include "thm/http_response_reader.hpp"
#include <string_view>
namespace thm::candidate {
namespace {
constexpr char lower(char c) noexcept {return c>='A'&&c<='Z'?static_cast<char>(c-'A'+'a'):c;}
constexpr bool iequal(std::string_view a,std::string_view b) noexcept {
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i)if(lower(a[i])!=lower(b[i]))return false;
    return true;
}
constexpr std::string_view trim(std::string_view s) noexcept {
    while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);
    while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);
    return s;
}
constexpr std::optional<std::size_t> length(std::string_view s) noexcept {
    if(s.empty()||s.front()=='0')return {};
    std::size_t n{};
    for(char c:s){
        if(c<'0'||c>'9')return {};
        auto digit=static_cast<std::size_t>(c-'0');
        if(n>(session_capacity-digit)/10)return {};
        n=n*10+digit;
    }
    return n;
}
}
std::optional<HttpResponse> parse_http_response(SessionPayload const& p) noexcept {
    if(p.token.lane!=TransportLane::http||!p.token.network.link||!p.token.network.address||
       !p.token.session||!p.token.operation||!p.size||p.size>p.bytes.size())return {};
    std::string_view input(reinterpret_cast<char const*>(p.bytes.data()),p.size);
    constexpr std::string_view status="HTTP/1.1 200 OK\r\n";
    if(!input.starts_with(status))return {};
    input.remove_prefix(status.size());
    std::optional<std::size_t> size;
    bool type=false,connection=false;
    for(;;){
        auto end=input.find("\r\n");if(end==std::string_view::npos)return {};
        auto line=input.substr(0,end);input.remove_prefix(end+2);
        if(line.empty())break;
        auto colon=line.find(':');if(colon==std::string_view::npos)return {};
        auto name=line.substr(0,colon);auto value=trim(line.substr(colon+1));
        if(iequal(name,"content-length")){
            if(size)return {};
            size=length(value);if(!size)return {};
        }else if(iequal(name,"content-type")){
            if(type||!iequal(value,"application/json"))return {};
            type=true;
        }else if(iequal(name,"connection")){
            if(connection||!iequal(value,"close"))return {};
            connection=true;
        }else return {};
    }
    if(!type||!size||input.size()!=*size)return {};
    HttpResponse result{p.token,*size,{}};
    for(std::size_t i=0;i<*size;++i)result.body[i]=static_cast<std::uint8_t>(input[i]);
    return result;
}
std::optional<HttpResponse> HttpResponseReader::read(SessionToken t,std::optional<NetworkTick> now) const noexcept {
    auto p=session_.read(t,now);
    return p?parse_http_response(*p):std::nullopt;
}
}
