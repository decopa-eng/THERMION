#include "thm/network_status_consumers.hpp"
namespace thm::candidate {
std::optional<NetworkStatus> DiagnosticsNetworkView::observe(std::optional<NetworkTick> now) const noexcept {
    auto s=source_.current(now);
    if(!s||!now||s->evaluated_at!=*now||s->observed_at>*now||!s->identity.link)return {};
    if(s->phase==LinkPhase::associated&&!s->identity.address)return s;
    if(addressed_identity(s,now))return s;
    return {};
}
}
