#include "thm/mock_auth.hpp"
#include <cstdint>
// Link-only fixture: synthetic identity observations, not real credentials.
namespace {
#if THM_WEB_RETAIN >= 11
volatile std::uint32_t auth_sink{};
#endif
}
void combined_auth_witness(){
#if THM_WEB_RETAIN >= 11
    using namespace thm;
    constexpr TrustScope scope{TrustTransport::http,1,1};
    constexpr AuthPolicy policy{{AuthRule{1,FixtureRole::viewer},AuthRule{2,FixtureRole::editor}},50};
    constexpr AuthObservation obs{scope,100,true};
    MockAuth owner(policy);
    auto const bound=owner.bind(obs,2,true,0);
    std::uint32_t sum=bound?bound->principal:0U;
    sum+=owner.observe(scope.transport,obs,1)?1U:0U;
    auto const decision=owner.authorize({scope,2,1,FixtureOperation::read_status,0},obs,1);
    sum+=static_cast<std::uint32_t>(decision.status);
    auto const port=owner.port();
    sum+=port.observe(port.context,scope.transport,obs,2)?1U:0U;
    auto const through_port=port.authorize(port.context,{scope,2,2,FixtureOperation::display_preference,10},obs,2);
    sum+=static_cast<std::uint32_t>(through_port.status);
    owner.revoke(scope,3);
    owner.revoke_all();
    auth_sink=sum;
#endif
}
