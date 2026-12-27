#pragma once
#include "thm/update_request.hpp"
#include "thm/maintenance_session.hpp"
namespace thm::candidate {
// Single serialized software request owner. Does not select a boot slot,
// write flash, confirm an image, or report physical update success.
class UpdateRequestOwner final {
    MaintenanceSession& session_;
    BootEvidencePort boot_;
    TransferVerificationPort transfer_;
    std::optional<UpdateRequest> active_{};
    std::optional<FlashTicket> ticket_{};
    [[nodiscard]] bool verified(UpdateRequest const&,std::optional<Tick>) noexcept;
public:
    UpdateRequestOwner(MaintenanceSession& s,BootEvidencePort b,TransferVerificationPort t) noexcept:
        session_(s),boot_(b),transfer_(t){}
    UpdateRequestOwner(UpdateRequestOwner const&)=delete;
    UpdateRequestOwner& operator=(UpdateRequestOwner const&)=delete;
    [[nodiscard]] std::optional<FlashTicket> request(UpdateRequest const&,std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult poll(std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult cancel(std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult complete(FlashTicket,bool,std::optional<Tick>) noexcept;
    [[nodiscard]] UpdateRequestPort port() & noexcept;
    UpdateRequestPort port() &&=delete;
};
}
