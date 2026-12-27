#pragma once
#include "thm/maintenance_authority.hpp"
#include "thm/mock_modes.hpp"
namespace thm::candidate {
// Borrowed serialized mode owner. Local authorization and quiescence are
// supplied by the simulated composition, not inferred from STOP.
struct MaintenanceModeEvidence {
    thm::ModeEvidence mode{};
    bool quiescent{};
    bool local_authorized{};
};
struct MaintenanceModeSource {
    void* context{};
    std::optional<MaintenanceModeEvidence> (*read)(void*) noexcept{};
};
class MaintenanceIntentOwner final {
    thm::MockModes& modes_;
    MaintenanceModeSource source_;
    std::optional<MaintenanceIntent> active_{};
    std::optional<Tick> last_now_{};
    std::uint64_t last_sequence_{};
    bool terminal_{};
    [[nodiscard]] std::optional<MaintenanceModeEvidence> observe(std::optional<Tick>) noexcept;
public:
    MaintenanceIntentOwner(thm::MockModes& modes,MaintenanceModeSource source) noexcept:modes_(modes),source_(source){}
    MaintenanceIntentOwner(MaintenanceIntentOwner const&)=delete;
    MaintenanceIntentOwner& operator=(MaintenanceIntentOwner const&)=delete;
    [[nodiscard]] std::optional<MaintenanceIntent> request(MaintenanceIntent,std::optional<Tick>) noexcept;
    [[nodiscard]] std::optional<MaintenanceIntent> current(std::optional<Tick>) noexcept;
    void revoke() noexcept {active_.reset();}
    [[nodiscard]] MaintenanceIntentPort port() & noexcept;
    MaintenanceIntentPort port() &&=delete;
};
}
