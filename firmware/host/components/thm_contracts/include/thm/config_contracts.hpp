#pragma once
#include "thm/contracts.hpp"
namespace thm {
inline constexpr std::uint32_t mock_config_schema=1;
inline constexpr std::uint32_t mock_config_contract_revision=2;
// Synthetic non-actuating preference record. No hardware values or intent.
struct MockPreferences {
    bool display_enabled{};
    std::uint8_t detail_level{};
    constexpr bool operator==(MockPreferences const&) const noexcept=default;
};
struct MockConfigRecord {
    std::uint32_t schema{};
    std::uint64_t generation{};
    MockPreferences preferences{};
    constexpr bool operator==(MockConfigRecord const&) const noexcept=default;
};
enum class ConfigReadStatus : std::uint8_t { unavailable, absent, corrupt, record };
struct ConfigRead {
    ConfigReadStatus status{};
    std::optional<MockConfigRecord> value{};
};
enum class ConfigCommit : std::uint8_t { not_committed, committed, unknown };
// Host-only transaction abstraction; no raw NVS handle, no per-key semantics.
struct ConfigStoragePort {
    void* context{};
    ConfigRead (*read)(void*) noexcept{};
    ConfigCommit (*commit)(void*,MockConfigRecord const&,MockConfigRecord const&) noexcept{};
    [[nodiscard]] bool valid() const noexcept {return context&&read&&commit;}
};
enum class ConfigStatus : std::uint8_t {
    unavailable, invalid_record, loaded, unauthorized, stale_generation,
    invalid_preferences, unchanged, exhausted, committed, not_committed, uncertain
};
struct ConfigUpdate {
    std::uint64_t expected_generation{};
    MockPreferences preferences{};
    bool authorized{}; // synthetic admission, not authentication
};
struct ConfigOutcome {
    ConfigStatus status{ConfigStatus::unavailable};
    bool accepted{};
    bool persistence_requested{};
    // Last confirmed fixture record, not a lease against external mutation.
    std::optional<MockConfigRecord> confirmed{};
};
}
