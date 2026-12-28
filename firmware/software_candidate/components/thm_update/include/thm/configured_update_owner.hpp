#pragma once
#include "thm/maintenance_status.hpp"
#include "thm/lease_completion_evidence.hpp"
#include "thm/update_request_owner.hpp"
namespace thm::candidate {
// Native composition; selection and boot are observations, not commands.
// Keep lease release distinct from a selected or confirmed image.
class ConfiguredUpdateOwner final {
    UpdateRequestOwner& update_;
    MaintenanceConfigPort config_;
    BootEvidencePort boot_;
    SelectionEvidencePort selection_;
    LeaseCompletionEvidencePort completion_;
    MaintenanceStatus status_{};
    std::optional<Tick> last_now_{};
    // Keep a watermark even when the public status becomes unknown.
    std::optional<BootEvidence> prior_boot_{};
    bool terminal_{},active_{},released_{},unresolved_release_{},selected_{},candidate_seen_{};
    [[nodiscard]] bool clock(std::optional<Tick>) noexcept;
public:
    ConfiguredUpdateOwner(UpdateRequestOwner& u,MaintenanceConfigPort c,BootEvidencePort b,SelectionEvidencePort s,LeaseCompletionEvidencePort completion={}) noexcept:
        update_(u),config_(c),boot_(b),selection_(s),completion_(completion){}
    ConfiguredUpdateOwner(ConfiguredUpdateOwner const&)=delete;
    ConfiguredUpdateOwner& operator=(ConfiguredUpdateOwner const&)=delete;
    [[nodiscard]] std::optional<FlashTicket> request(UpdateRequest const&,std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult poll(std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult cancel(FlashTicket,std::optional<Tick>) noexcept;
    [[nodiscard]] LeaseResult complete(FlashTicket,bool,std::optional<Tick>) noexcept;
    // Necessary selection precondition, not an execution grant.
    [[nodiscard]] bool selection_ready(UpdateRequest const&,FlashTicket,std::optional<Tick>) noexcept;
    [[nodiscard]] MaintenanceStatus observe(std::optional<Tick>) noexcept;
    [[nodiscard]] UpdateRequestPort request_port() & noexcept;
    UpdateRequestPort request_port() &&=delete;
    [[nodiscard]] MaintenanceStatusPort status_port() & noexcept;
    MaintenanceStatusPort status_port() &&=delete;
};
}
