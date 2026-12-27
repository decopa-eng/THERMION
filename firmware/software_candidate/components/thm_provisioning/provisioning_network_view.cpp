#include "thm/network_status_consumers.hpp"
namespace thm::candidate {
bool ProvisioningNetworkView::associated(std::optional<NetworkTick> now) const noexcept {
    auto s=source_.current(now);
    return s&&now&&s->evaluated_at==*now&&s->observed_at<=*now&&s->identity.link&&
        ((s->phase==LinkPhase::associated&&!s->identity.address)||addressed_identity(s,now).has_value());
}
}
