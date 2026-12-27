#pragma once
#include "thm/maintenance_config.hpp"
namespace thm::candidate {
// Simulated compare-and-replace durable store. Migration changes schema only,
// preserves preferences, and requires readability by both images.
class MaintenanceConfigOwner final {
    MaintenanceConfigStorage storage_;
    MigrationPlan const plan_;
    std::optional<MaintenanceConfigRecord> current_{},watermark_{};
    std::optional<Tick> last_now_{};
    bool terminal_{};
    [[nodiscard]] bool readable(MaintenanceConfigRecord) const noexcept;
    [[nodiscard]] bool clock(std::optional<Tick>) noexcept;
public:
    MaintenanceConfigOwner(MaintenanceConfigStorage s,MigrationPlan p) noexcept:storage_(s),plan_(p){}
    MaintenanceConfigOwner(MaintenanceConfigOwner const&)=delete;
    MaintenanceConfigOwner& operator=(MaintenanceConfigOwner const&)=delete;
    [[nodiscard]] bool reload(std::optional<Tick>) noexcept;
    [[nodiscard]] MigrationCommit migrate(std::uint64_t expected,bool authorized,std::optional<Tick>) noexcept;
    [[nodiscard]] bool compatible(UpdateRequest const&,std::optional<Tick>) noexcept;
    [[nodiscard]] MaintenanceConfigPort port() & noexcept;
    MaintenanceConfigPort port() &&=delete;
};
}
