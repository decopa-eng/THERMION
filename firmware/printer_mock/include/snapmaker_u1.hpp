#pragma once
#include "moonraker_mapping.hpp"

namespace thm::printer_mock {
inline constexpr std::uint32_t snapmaker_u1_revision=1;
enum class SnapmakerFamily : std::uint8_t { unknown, u1, original, sm2, artisan, j1 };
enum class SnapmakerDialect : std::uint8_t { unknown, moonraker_query, legacy_sacp };
// Independently supplied fixture qualification, not device discovery or trust.
struct U1Qualification {
    Session session{};
    SnapmakerFamily family{};
    SnapmakerDialect dialect{};
    Evidence qualified{};
    Evidence object_inventory{};
    std::uint64_t selected_sensor{};
};
struct U1Query {
    Session session{};
    std::uint64_t request_id{};
    Evidence correlated{},ready{},complete_query{};
    MoonrakerPatch fields{};
};
enum class U1Result : std::uint8_t { ignored, retired, observed };
// Full solicited query witness only. No subscription, network or authority.
class U1Observer final {
    Observer observer_{};
    std::optional<Context> context_{};
    std::uint64_t selected_sensor_{},last_request_{};
public:
    [[nodiscard]] bool begin(Context const&,U1Qualification const&,std::uint64_t now) noexcept;
    void retire() noexcept;
    [[nodiscard]] U1Result apply(U1Query const&,std::uint64_t now) noexcept;
    [[nodiscard]] View observe(std::uint64_t now) noexcept;
};
}
