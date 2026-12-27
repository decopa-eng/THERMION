#pragma once
#include "thm/maintenance_status.hpp"
namespace thm::candidate {
class MaintenanceStatusReader final {
    MaintenanceStatusPort source_;
public:
    explicit MaintenanceStatusReader(MaintenanceStatusPort s) noexcept:source_(s){}
    [[nodiscard]] MaintenanceStatus observe(std::optional<Tick> now) const noexcept;
};
}
