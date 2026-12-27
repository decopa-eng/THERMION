#include "thm/network_status_consumers.hpp"
namespace thm::candidate {
std::optional<NetworkIdentity> ApiNetworkView::identity(std::optional<NetworkTick> now) const noexcept {
    return addressed_identity(source_.current(now),now);
}
}
