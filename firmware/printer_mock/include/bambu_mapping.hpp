#pragma once
#include "printer_observation.hpp"
#include <string_view>

namespace thm::printer_mock {
inline constexpr std::uint32_t bambu_mapping_revision=1;
enum class ReportKind : std::uint8_t { full, delta };
// Predecoded, externally qualified legacy dialect only. The report ordinal
// is a synthetic local continuity witness, NOT a Bambu MQTT sequence ID.
struct BambuReport {
    Session session{};
    std::uint64_t ordinal{};
    ReportKind kind{};
    Evidence continuity{};
    std::optional<Sample<std::string_view>> legacy_job{};
    std::optional<Sample<std::int32_t>> chamber_millicelsius{};
};
enum class BambuResult : std::uint8_t { ignored, retired, observed };
// Separate advisory owner. No commands, resync requests or network I/O.
class BambuObserver final {
    Observer observer_{};
    std::optional<Context> context_{};
    std::uint64_t ordinal_{};
public:
    [[nodiscard]] bool begin(Context const&,std::uint64_t now) noexcept;
    void retire() noexcept;
    [[nodiscard]] BambuResult apply(BambuReport const&,std::uint64_t now) noexcept;
    [[nodiscard]] View observe(std::uint64_t now) noexcept;
};
}
