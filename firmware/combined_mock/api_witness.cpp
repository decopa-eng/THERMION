#include "thm/mock_ingress.hpp"
#include "thm/mock_auth.hpp"
#include <array>
#include <cstdint>
// Static link-only composition: exercise the existing trusted AuthPort
// with synthetic metadata and exact three-byte fixture bodies. No actual
// credentials, network parser, application mutation or physical command.
namespace {
#if THM_WEB_RETAIN == 12
volatile std::uint32_t api_sink{};
#endif
}
void combined_api_witness(){
#if THM_WEB_RETAIN == 12
    using namespace thm;
    constexpr TrustScope scope{TrustTransport::http,1,1};
    constexpr AuthPolicy policy{{AuthRule{1,FixtureRole::viewer},AuthRule{2,FixtureRole::editor}},50};
    constexpr AuthObservation obs{scope,100,true};
    MockAuth owner(policy);
    auto const bound=owner.bind(obs,2,true,0);
    std::uint32_t sum=bound?bound->principal:0U;
    auto const port=owner.port();
    constexpr std::array<std::uint8_t,3> read{1,1,0},pref{1,2,10},bad{1,255,0};
    auto const first=validate_mock_ingress(read,scope,2,1,obs,port,1);
    auto const second=validate_mock_ingress(pref,scope,2,2,obs,port,2);
    auto const malformed=validate_mock_ingress(bad,scope,2,3,obs,port,3);
    sum+=static_cast<std::uint32_t>(first.status)+static_cast<std::uint32_t>(second.status)+
        static_cast<std::uint32_t>(malformed.status);
    if(first.candidate)sum+=first.candidate->principal;
    if(second.candidate)sum+=second.candidate->value;
    owner.revoke(scope,4);
    auto const revoked=validate_mock_ingress(read,scope,2,4,obs,port,4);
    sum+=static_cast<std::uint32_t>(revoked.status);
    api_sink=sum;
#endif
}
