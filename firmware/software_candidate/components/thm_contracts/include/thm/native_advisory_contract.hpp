#pragma once
#include "thm/network_session.hpp"
#include "printer_advisory_model.hpp"
namespace thm::candidate {
namespace pa=thm::offline;
struct AdvisoryRevisions {std::uint64_t activity{},progress{},chamber{};};
struct NativeAdvisory {
    std::optional<NetworkIdentity> network{};
    std::optional<TransportLane> lane{};
    pa::PrinterAdvisory observation{};
    AdvisoryRevisions revisions{};
};
struct AdvisoryPort {
    void* context{};
    NativeAdvisory (*read)(void*,std::optional<NetworkTick>) noexcept{};
    [[nodiscard]] NativeAdvisory current(std::optional<NetworkTick> now) const noexcept {
        return context&&read?read(context,now):NativeAdvisory{};
    }
};
// Passive mode-side projection, never a mode request or safety input.
class ModesAdvisoryReader final {
    AdvisoryPort source_;
public:
    explicit ModesAdvisoryReader(AdvisoryPort p) noexcept:source_(p){}
    [[nodiscard]] NativeAdvisory recheck(NativeAdvisory const&,NetworkIdentity,TransportLane,pa::PrinterSession,
        std::optional<NetworkTick>,NetworkTick maximum_age) const noexcept;
};
}
