#include "update_reconciliation.hpp"

namespace thm::update_mock {
Reconciliation reconcile_restart(std::span<std::uint8_t const> first,
    std::span<std::uint8_t const> second,RestartContext const& context,
    BootObservation const& boot) noexcept {
    auto const a=decode_checkpoint(first),b=decode_checkpoint(second);
    if(!a||!b)return Reconciliation::record_unavailable;
    // Do not infer a winner from a larger generation or sequence. A valid
    // CRC and two equal copies still do not establish authenticity or age.
    if(*a!=*b)return Reconciliation::record_conflict;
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
