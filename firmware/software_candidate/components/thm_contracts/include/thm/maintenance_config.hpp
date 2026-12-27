#pragma once
#include "thm/update_request.hpp"
namespace thm::candidate {
// Synthetic versioned preferences, no thermal or actuator configuration.
struct MaintenanceConfigRecord {
    std::uint64_t generation{};
    std::uint32_t schema{};
    std::uint32_t preference{};
    constexpr bool operator==(MaintenanceConfigRecord const&) const noexcept=default;
};
struct SchemaRange {
    std::uint32_t minimum{},maximum{};
    [[nodiscard]] constexpr bool accepts(std::uint32_t schema) const noexcept {
        return minimum&&minimum<=schema&&schema<=maximum;
    }
};
struct MigrationPlan {
    CandidateImage image{};
    BootIdentity rollback{};
    SchemaRange candidate_reader{},rollback_reader{};
    std::uint32_t target_schema{};
};
enum class MigrationCommit : std::uint8_t { refused, committed, uncertain };
struct MaintenanceConfigStorage {
    void* context{};
    std::optional<MaintenanceConfigRecord> (*read)(void*) noexcept{};
    MigrationCommit (*replace)(void*,MaintenanceConfigRecord,MaintenanceConfigRecord) noexcept{};
};
struct MaintenanceConfigPort {
    void* context{};
    bool (*check)(void*,UpdateRequest const&,std::optional<Tick>) noexcept{};
    [[nodiscard]] bool compatible(UpdateRequest const& r,std::optional<Tick> now) const noexcept {
        return context&&check&&check(context,r,now);
    }
};
}
