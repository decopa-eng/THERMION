#pragma once
#include "sacp_frame.hpp"
#include "snapmaker_bed.hpp"

namespace thm::printer_mock {
inline constexpr std::uint32_t sacp_bed_request_revision=1;
// Independently qualified fixture routing; no command generation.
struct BedRoute {
    std::uint8_t local{},remote{},command_set{},command_id{};
    Evidence qualified{};
};
enum class BedRequestStatus : std::uint8_t {
    ignored, idle, pending, retired, remote_error, observed
};
struct BedDelivery {
    BedRequestStatus status{};
    std::optional<BedObservation> observation{};
};
// Single outstanding read-only fixture. Exact frame is revalidated here;
// transport session, route and acquisition provenance remain external.
class BedRequestOwner final {
    std::optional<BedScope> scope_{};
    BedRoute route_{};
    std::optional<std::uint16_t> pending_{};
    std::uint16_t last_sequence_{};
    std::uint64_t generation_floor_{},last_now_{},deadline_{};
    bool has_time_{};
    bool advance(std::uint64_t now) noexcept;
public:
    BedRequestOwner() noexcept=default;
    BedRequestOwner(BedRequestOwner const&)=delete;
    BedRequestOwner& operator=(BedRequestOwner const&)=delete;
    [[nodiscard]] bool begin(BedScope const&,BedRoute const&,std::uint64_t now) noexcept;
    void retire() noexcept;
    [[nodiscard]] BedRequestStatus poll(Session const&,std::uint64_t now) noexcept;
    // Register an externally issued fixture query, never send bytes.
    [[nodiscard]] bool expect(Session const&,std::uint16_t sequence,
                              std::uint64_t now,std::uint64_t timeout) noexcept;
    [[nodiscard]] BedDelivery receive(Session const&,std::span<std::uint8_t const>,
                                      std::uint64_t now) noexcept;
};
}
