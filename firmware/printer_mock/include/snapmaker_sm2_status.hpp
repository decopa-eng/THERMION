#pragma once
#include "printer_observation.hpp"
#include "snapmaker_identity.hpp"

namespace thm::printer_mock {
inline constexpr std::uint32_t sm2_status_revision=1;
// Source-specific screen representation, NOT a demonstrated LAN dialect.
enum class Sm2Representation : std::uint8_t { unknown, controller_screen_status };
enum class Sm2CoarseState : std::uint8_t {
    unclassified, work_or_transition, pause_or_transition
};
struct Sm2Scope {
    Session session{};
    SnapmakerFamily family{};
    Sm2Representation representation{};
    Evidence qualified{};
    std::uint64_t max_age{};
};
struct Sm2Sample {
    Session session{};
    std::uint64_t sequence{},observed_at{};
    Evidence integrity{},status_available{};
    std::uint8_t screen_code{};
};
struct Sm2View {
    std::optional<Session> session{};
    FieldView<Sm2CoarseState> screen{};
};
enum class Sm2Result : std::uint8_t { ignored, retired, observed };
// Distinct state namespace. Deliberately exposes no Job, heater, nozzle, bed,
// chamber, fan or actuator field. Serialized host-only fixture.
class Sm2StatusObserver final {
    std::optional<Sm2Scope> scope_{};
    std::optional<Sm2Sample> sample_{};
    std::uint64_t generation_floor_{},session_start_{},last_now_{};
    bool has_time_{};
    bool clock(std::uint64_t now) noexcept;
public:
    Sm2StatusObserver() noexcept=default;
    Sm2StatusObserver(Sm2StatusObserver const&)=delete;
    Sm2StatusObserver& operator=(Sm2StatusObserver const&)=delete;
    [[nodiscard]] bool begin(Sm2Scope const&,std::uint64_t now) noexcept;
    void retire() noexcept;
    [[nodiscard]] Sm2Result apply(Sm2Sample const&,std::uint64_t now) noexcept;
    [[nodiscard]] Sm2View observe(std::uint64_t now) noexcept;
};
}
