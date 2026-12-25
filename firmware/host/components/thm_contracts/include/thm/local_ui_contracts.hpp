#pragma once
#include "thm/mode_contracts.hpp"
#include "thm/diagnostic_contracts.hpp"
namespace thm {
inline constexpr std::uint32_t local_ui_mock_revision=2;
// Synthetic local input stream, not a GPIO or authenticated physical source.
struct LocalInputEvent {
    std::uint64_t session{};
    std::uint64_t sequence{};
    std::uint64_t authority{};
    MockIntent intent{};
    Tick expires_at{};
    bool loss{};
};
// Separate STOP port: no queue, diagnostic or clock prerequisite.
struct LocalStopPort {
    void* context{};
    void (*stop)(void*) noexcept{};
};
struct LocalIntentPort {
    void* context{};
    ModeResult (*submit)(void*,ModeRequest const&) noexcept{};
};
enum class LocalInputStatus : std::uint8_t {
    forwarded, invalid, replay, stream_lost, unavailable
};
enum class LocalStopStatus : std::uint8_t { delivered_mock, unavailable };
struct LocalInputResult {
    LocalInputStatus status{};
    std::optional<ModeResult> mode_result{};
    std::optional<LocalStopStatus> loss_stop{};
};
enum class LocalDisplayStatus : std::uint8_t { unavailable, historical, timed_history };
struct LocalDisplay {
    LocalDisplayStatus status{};
    std::optional<std::uint64_t> session{};
    std::size_t retained{};
    std::uint64_t evicted{},rejected{};
    bool loss_known{};
    bool counters_saturated{};
    std::optional<DiagnosticEvent> latest{};
    std::optional<Tick> capture_age{};
    std::optional<Tick> snapshot_evaluated_at{}; // historical evaluation, not current consumer time
    // No observation of physical heater/fan effect or current safety state.
    [[nodiscard]] constexpr std::optional<bool> heater_applied() const noexcept {return {};}
    [[nodiscard]] constexpr std::optional<bool> fan_rotation() const noexcept {return {};}
};
}
