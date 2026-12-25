// Static retention only. Never invoke any referenced operation.
// Original host fixture API addresses; no provider, storage, device, or I/O.
#include "printer_observation.hpp"
#include "moonraker_mapping.hpp"
#include "prusalink_mapping.hpp"
#include "bambu_mapping.hpp"
#include "snapmaker_u1.hpp"
#include "snapmaker_sm2_status.hpp"
#include "snapmaker_bed.hpp"
#include "sacp_stream.hpp"
#include "sacp_bed_request.hpp"
#include "update_lifecycle.hpp"
#include "update_checkpoint.hpp"
#include "update_reconciliation.hpp"
#include "update_maintenance.hpp"

namespace {
template<class F> [[gnu::noinline]] void retain(F f) noexcept {
    F volatile address=f;
    (void)address;
}
}
void retain_extension() noexcept {
    namespace p=thm::printer_mock;
    namespace u=thm::update_mock;
    retain(&p::Observer::begin);retain(&p::Observer::retire);
    retain(&p::Observer::apply);retain(&p::Observer::observe);
    retain(&p::map_moonraker);retain(&p::map_prusalink);
    retain(&p::BambuObserver::begin);retain(&p::BambuObserver::retire);
    retain(&p::BambuObserver::apply);retain(&p::BambuObserver::observe);
    retain(&p::U1Observer::begin);retain(&p::U1Observer::retire);
    retain(&p::U1Observer::apply);retain(&p::U1Observer::observe);
    retain(&p::Sm2StatusObserver::begin);retain(&p::Sm2StatusObserver::retire);
    retain(&p::Sm2StatusObserver::apply);retain(&p::Sm2StatusObserver::observe);
    retain(&p::decode_bed);retain(&p::inspect_sacp_prefix);retain(&p::inspect_sacp);
    retain(&p::SacpStream::begin);retain(&p::SacpStream::retire);
    retain(&p::SacpStream::poll);retain(&p::SacpStream::feed);retain(&p::SacpStream::take);
    retain(&p::BedRequestOwner::begin);retain(&p::BedRequestOwner::retire);
    retain(&p::BedRequestOwner::poll);retain(&p::BedRequestOwner::expect);retain(&p::BedRequestOwner::receive);
    retain(&u::assess);retain(&u::Lifecycle::begin);retain(&u::Lifecycle::record);
    retain(&u::Lifecycle::interrupt);retain(&u::Lifecycle::observe_prior);retain(&u::Lifecycle::view);
    retain(&u::encode_checkpoint);retain(&u::decode_checkpoint);retain(&u::inspect_restart);
    retain(&u::reconcile_restart);retain(&u::assess_maintenance);
}
