#pragma once
#include "thm/maintenance_status.hpp"
namespace thm::qualification {
// Read-only projection of a fresh software owner report. Never a writer,
// boot selector, release authorization or proof of installed image.
struct ProductMaintenanceView {
    candidate::MaintenancePhase phase{candidate::MaintenancePhase::unknown};
    bool transfer_verified{},release_observed{},selection_observed{},running_observed{};
};
[[nodiscard]] inline ProductMaintenanceView present_product_maintenance(
    candidate::MaintenanceStatus const& s,std::optional<candidate::Tick> now) noexcept {
    using namespace candidate;using P=MaintenancePhase;
    if(!now||s.evaluated_at!=now||s.phase==P::unknown)return {};
    if(s.phase==P::idle)return (!s.request&&!s.ticket&&!s.running)?ProductMaintenanceView{P::idle}:ProductMaintenanceView{};
    if(s.phase==P::refused)return (!s.ticket&&!s.running)?ProductMaintenanceView{P::refused}:ProductMaintenanceView{};
    if(!s.request||!s.ticket||!s.ticket->sequence)return {};
    auto const& r=*s.request;
    if(!r.intent.sequence||!r.intent.mode_generation||!r.intent.config_generation||
       !r.image.bytes||!r.image.layout||!known_slot(r.image.target)||!known_digest(r.image.digest)||
       !r.rollback.generation||!known_slot(r.rollback.slot)||!known_digest(r.rollback.digest)||
       r.image.target==r.rollback.slot||r.image.digest==r.rollback.digest)return {};
    switch(s.phase){
    case P::admitted_verified_transfer:case P::draining:
        return !s.running?ProductMaintenanceView{s.phase,true,false,false,false}:ProductMaintenanceView{};
    case P::lease_released:case P::drained_released:
        return !s.running?ProductMaintenanceView{s.phase,true,true,false,false}:ProductMaintenanceView{};
    case P::selected:
        return !s.running?ProductMaintenanceView{s.phase,true,true,true,false}:ProductMaintenanceView{};
    case P::running_pending:case P::running_rejected:case P::confirmed:case P::rolled_back:
        if(!s.running||s.running->generation<=r.rollback.generation)return {};
        if(s.phase==P::rolled_back){
            if(s.running->slot!=r.rollback.slot||s.running->digest!=r.rollback.digest)return {};
        }else if(s.running->slot!=r.image.target||s.running->digest!=r.image.digest)return {};
        return {s.phase,true,true,true,true};
    default:return {};
    }
}
[[nodiscard]] constexpr char const* product_maintenance_phase(candidate::MaintenancePhase p) noexcept {
    using P=candidate::MaintenancePhase;
    switch(p){
    case P::idle:return "idle";
    case P::refused:return "refused";
    case P::admitted_verified_transfer:return "verified_transfer";
    case P::draining:return "draining";
    case P::lease_released:return "lease_released";
    case P::drained_released:return "drained_released";
    case P::selected:return "selected";
    case P::running_pending:return "running_pending";
    case P::running_rejected:return "running_rejected";
    case P::confirmed:return "confirmed";
    case P::rolled_back:return "rolled_back";
    default:return "unknown";
    }
}
[[noreturn]] void product_maintenance_fixture();
}
