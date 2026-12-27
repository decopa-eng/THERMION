#include "thm/maintenance_status_reader.hpp"
namespace thm::candidate {
MaintenanceStatus MaintenanceStatusReader::observe(std::optional<Tick> now) const noexcept {
    auto s=source_.current(now);
    if(!now||s.evaluated_at!=now)return {MaintenancePhase::unknown,{},{},now,{}};
    return s;
}
}
