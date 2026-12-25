#include "update_reconciliation.hpp"
#include <algorithm>

namespace thm::update_mock {
Reconciliation reconcile_restart(std::span<std::uint8_t const> first,
    std::span<std::uint8_t const> second,RestartContext const& context,
    BootObservation const& boot) noexcept {
    // Revision 1 is a canonical fixed-width encoding: every payload byte
    // denotes a field, reserved bytes are fixed and the CRC is deterministic.
    // Validate equal bytes once; unequal bytes must BOTH be valid before
    // reporting conflict, preserving record_unavailable precedence.
    if(first.size()!=checkpoint_bytes||second.size()!=checkpoint_bytes)
        return Reconciliation::record_unavailable;
    if(!std::equal(first.begin(),first.end(),second.begin())){
        if(inspect_restart(first)!=RestartDisposition::fresh_reconciliation_required||
           inspect_restart(second)!=RestartDisposition::fresh_reconciliation_required)
            return Reconciliation::record_unavailable;
        return Reconciliation::record_conflict;
    }
    auto const a=decode_checkpoint(first);
    if(!a)return Reconciliation::record_unavailable;
    // Equal valid copies still establish neither authenticity nor age.
    if(!context.epoch||context.context_evidence!=Finding::verified)
        return Reconciliation::context_unverified;
    if(a->request!=context.expected_request||a->prior!=context.expected_prior||
       a->request.image.target!=context.current_target)
        return Reconciliation::historical_identity_mismatch;
    if(boot.finding!=Finding::verified)return Reconciliation::boot_unverified;
    if(boot.epoch!=context.epoch||boot.bound!=a->request)
        return Reconciliation::boot_scope_mismatch;
    if(boot.running==a->request.image)return Reconciliation::candidate_running_observed;
    if(boot.running==a->prior)return Reconciliation::prior_running_observed;
    return Reconciliation::running_identity_mismatch;
}
}
