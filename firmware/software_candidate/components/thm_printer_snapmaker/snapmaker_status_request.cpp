#include "thm/snapmaker_status_request.hpp"
namespace thm::candidate {
std::optional<SnapmakerStatusRequest> make_snapmaker_status_request(
    SnapmakerProfile profile,std::string_view token) noexcept {
    // Conservative documented UUID-shaped token subset; reject rather than
    // attempt arbitrary URI escaping. No assumption about token validity.
    if(profile!=SnapmakerProfile::legacy_printing_only||token.size()!=36)return {};
    for(std::size_t i=0;i<token.size();++i){
        char c=token[i];
        if(i==8||i==13||i==18||i==23){if(c!='-')return {};}
        else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return {};
    }
    constexpr std::string_view query="?token=";
    static_assert(snapmaker_status_query.size()+query.size()+36<=SnapmakerStatusRequest::capacity);
    SnapmakerStatusRequest out{};
    for(auto part:{snapmaker_status_query,query,token})
        for(char c:part)out.bytes[out.size++]=c;
    return out;
}
}
