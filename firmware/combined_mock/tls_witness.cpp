#include "thm/mock_tls_policy.hpp"
#include <cstdint>
// Link-only fixture: no actual TLS, certificate or trust evidence.
namespace {
#if THM_WEB_RETAIN >= 10
volatile std::uint32_t tls_sink{};
#endif
}
void combined_tls_witness(){
#if THM_WEB_RETAIN >= 10
    using namespace thm;
    constexpr std::uint64_t link=1;
    constexpr TrustScope scope{TrustTransport::http,link,1};
    constexpr TrustScope second{TrustTransport::mqtt,link,1};
    constexpr TrustPolicy policy{{TrustRule{7,1},TrustRule{8,2},TrustRule{9,3}},1,50};
    MockTlsPolicy owner(policy);
    std::uint32_t sum{};
    auto const challenge=owner.begin(scope,link,0);
    if(challenge){
        auto const decision=owner.evaluate({*challenge,7,1,true,true,true,true},link,1);
        sum+=static_cast<std::uint32_t>(decision.status)+decision.peer;
    }
    auto const pending=owner.begin(second,link,1);
    if(pending)sum+=1U;
    owner.cancel(second,link,2);
    owner.revoke_all();
    tls_sink=sum;
#endif
}
