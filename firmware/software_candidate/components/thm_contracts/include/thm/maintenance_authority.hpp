#pragma once
#include "thm/flash_lease.hpp"
namespace thm::candidate {
// Synthetic non-actuating maintenance scope only. No physical permit.
struct MaintenanceIntent {
    std::uint64_t sequence{},mode_generation{},config_generation{};
    Tick expiry{};
    constexpr bool operator==(MaintenanceIntent const&) const noexcept=default;
};
struct MaintenanceIntentPort {
    void* context{};
    std::optional<MaintenanceIntent> (*read)(void*,std::optional<Tick>) noexcept{};
    [[nodiscard]] std::optional<MaintenanceIntent> current(std::optional<Tick> now) const noexcept {
        return context&&read?read(context,now):std::nullopt;
    }
};
struct MaintenanceAdmissionPort {
    void* context{};
    bool (*check)(void*,MaintenanceIntent,std::optional<Tick>) noexcept{};
    [[nodiscard]] bool admitted(MaintenanceIntent t,std::optional<Tick> now) const noexcept {
        return context&&check&&check(context,t,now);
    }
};
}
