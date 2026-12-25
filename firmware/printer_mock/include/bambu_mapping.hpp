#pragma once
#include "printer_observation.hpp"
#include <string_view>

namespace thm::printer_mock {
inline constexpr std::uint32_t bambu_mapping_revision=2;
enum class ReportKind : std::uint8_t { full, delta };
// Explicit synthetic unit qualification for this session; no model inference.
enum class PackedUnits : std::uint8_t { unknown, whole_celsius };
// Predecoded, externally qualified dialect only. The report ordinal
// is a synthetic local continuity witness, NOT a Bambu MQTT sequence ID.
struct BambuReport {
    Session session{};
    std::uint64_t ordinal{};
    ReportKind kind{};
    Evidence continuity{};
    std::optional<Sample<std::string_view>> legacy_job{};
    // Legacy value already normalized by a separately qualified producer.
    std::optional<Sample<std::int32_t>> chamber_millicelsius{};
    // Low 16 bits current, high 16 bits target. Target is never published.
    std::optional<Sample<std::uint32_t>> packed_chamber{};
};
enum class BambuResult : std::uint8_t { ignored, retired, observed };
// Separate advisory owner. No commands, resync requests or network I/O.
class BambuObserver final {
    Observer observer_{};
    std::optional<Context> context_{};
    std::uint64_t ordinal_{};
    PackedUnits units_{PackedUnits::unknown};
public:
    [[nodiscard]] bool begin(Context const&,std::uint64_t now,PackedUnits units=PackedUnits::unknown) noexcept;
    void retire() noexcept;
    [[nodiscard]] BambuResult apply(BambuReport const&,std::uint64_t now) noexcept;
    [[nodiscard]] View observe(std::uint64_t now) noexcept;
};
}
