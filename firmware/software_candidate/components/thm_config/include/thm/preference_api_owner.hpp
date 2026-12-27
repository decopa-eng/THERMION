#pragma once
#include "thm/preference_api.hpp"
#include "thm/mock_config.hpp"
#include <array>
namespace thm::candidate {
// Serialized local control composition. One owner, two origin-bound ports.
// Storage and approval callbacks must not mutate other owners or reenter storage.
// Explicit recovery/reload remains with the actual MockConfig owner.
class PreferenceApiOwner final {
    thm::MockConfig& config_;
    PreferenceApproval approval_;
    NetworkTick const ttl_;
    std::array<std::uint64_t,2> sequences_{};
    std::optional<NetworkTick> last_now_{};
    bool busy_{},terminal_{};
    [[nodiscard]] PreferenceReply execute(PreferenceOrigin,PreferenceRequest,std::optional<NetworkTick>) noexcept;
public:
    PreferenceApiOwner(thm::MockConfig& c,PreferenceApproval a,NetworkTick ttl) noexcept:config_(c),approval_(a),ttl_(ttl){}
    PreferenceApiOwner(PreferenceApiOwner const&)=delete;
    PreferenceApiOwner& operator=(PreferenceApiOwner const&)=delete;
    [[nodiscard]] PreferencePort api_port() & noexcept;
    PreferencePort api_port() &&=delete;
    [[nodiscard]] PreferencePort provisioning_port() & noexcept;
    PreferencePort provisioning_port() &&=delete;
};
}
