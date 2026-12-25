#include "thm/mock_http_session.hpp"
#include "thm/mock_http_request.hpp"
#include <array>
#include <cstdint>
// Static retention only. Synthetic link token and peer result are not
// authentic network or trust evidence. Never run or flash this witness.
namespace {
#if THM_WEB_RETAIN == 7
volatile std::uint32_t http_sink{};
#endif
}
void combined_http_witness(){
#if THM_WEB_RETAIN == 7
    using namespace thm;
    constexpr std::uint64_t link=1;
    constexpr HttpSessionIdentity sid{link,1};
    constexpr RequestIdentity rid{sid,1};
    MockHttpSession session({7,100,2});
    MockHttpRequest request({50,2,64});
    std::uint32_t sum=static_cast<std::uint32_t>(session.begin(link,0));
    sum+=static_cast<std::uint32_t>(session.event({sid,1,HttpEventKind::connected},link,0));
    sum+=static_cast<std::uint32_t>(session.event({sid,2,HttpEventKind::trust_result,PeerVerdict::verified,7},link,0));
    sum+=static_cast<std::uint32_t>(session.event({sid,3,HttpEventKind::application_ready},link,0));
    sum+=static_cast<std::uint32_t>(request.begin(session.observe(link,0),0));
    constexpr std::array<std::uint8_t,2> bytes{1,2};
    sum+=static_cast<std::uint32_t>(request.response(rid,bytes.size(),session.observe(link,0),0));
    sum+=static_cast<std::uint32_t>(request.append(rid,0,bytes,session.observe(link,0),0));
    sum+=static_cast<std::uint32_t>(request.complete(rid,session.observe(link,0),0));
    auto const copied=request.copy_response(rid,session.observe(link,0),0);
    if(copied)for(std::size_t i=0;i<copied->size&&i<copied->bytes.size();++i)sum+=copied->bytes[i];
    sum+=static_cast<std::uint32_t>(request.decide(rid,ApplicationVerdict::accepted,session.observe(link,0),0));
    auto const view=request.observe(session.observe(link,0),0);
    sum+=static_cast<std::uint32_t>(view.phase);
    request.cancel();
    sum+=static_cast<std::uint32_t>(request.cleanup_complete(rid,session.observe(link,0),0));
    session.cancel();
    sum+=static_cast<std::uint32_t>(session.cleanup_complete(sid,link,0));
    http_sink=sum;
#endif
}
