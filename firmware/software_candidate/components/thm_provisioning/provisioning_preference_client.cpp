#include "thm/preference_api.hpp"
namespace thm::candidate {
PreferenceReply ProvisioningPreferenceClient::submit(PreferenceRequest const& r,std::optional<NetworkTick> now) const noexcept {
    return port_.context&&port_.submit?port_.submit(port_.context,r,now):PreferenceReply{};
}
}
