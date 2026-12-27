#pragma once
#include "thm/bambu_report_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/snapmaker_status_observation.hpp"
#include <variant>
namespace thm::qualification {
// One selected read-only provider per application lifetime. In-place
// variant storage: no simultaneous provider objects, heap or fallback.
// Borrowed network owner outlives this instance. Serialized caller;
// no discovery, socket creation, printer commands or thermal authority.
class CandidatePrinter final {
    std::variant<std::monostate,candidate::BambuReportOwner,candidate::MoonrakerOwner,
        candidate::PrusaLinkOwner,candidate::SnapmakerStatusOwner> owner_{};
    bool closed_{};
public:
    CandidatePrinter() noexcept=default;
    CandidatePrinter(CandidatePrinter const&)=delete;
    CandidatePrinter& operator=(CandidatePrinter const&)=delete;
    [[nodiscard]] bool select(candidate::NetworkStatusPort,candidate::pa::AdvisoryConfig,
        std::string_view serial={},candidate::SnapmakerProfile=candidate::SnapmakerProfile::unconfirmed) noexcept;
    [[nodiscard]] bool begin(candidate::NetworkIdentity,std::uint64_t session,
        candidate::NetworkTick duration) noexcept;
    // Complete bounded frame supplied by a separate transport owner.
    // No partial delivery, implicit retry or caller-supplied receipt time.
    [[nodiscard]] bool submit(candidate::SessionToken,std::span<std::uint8_t const>,
        candidate::NetworkTick duration) noexcept;
    [[nodiscard]] candidate::NativeAdvisory view() noexcept;
    void close() noexcept;
};
}
