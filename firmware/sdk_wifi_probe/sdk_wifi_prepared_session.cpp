#include "sdk_wifi_prepared_session.hpp"
namespace thm {
WifiSessionBinding SdkWifiPreparedSession::bind(SdkWifiBootPreparation& boot) noexcept {
    if(binding_!=WifiSessionBinding::fresh)return binding_;
    auto* netif=boot.consume();
    if(!netif)return binding_=WifiSessionBinding::unavailable;
    // Construct directly in stable storage; never move a registered callback context.
    netif_=netif;
    teardown_.emplace(netif);
    binding_=teardown_->attach()==WifiRegistrationPhase::attached?
        WifiSessionBinding::bound:WifiSessionBinding::quarantined;
    return binding_;
}
WifiStartPhase SdkWifiPreparedSession::request_start(std::uint64_t now,std::uint64_t deadline,
    bool exclusive_sta,bool initial_producers_quiescent,bool upstream_loss_accounted) noexcept {
    if(binding_!=WifiSessionBinding::bound||teardown_->phase()!=WifiTeardownPhase::fresh){
        start_.invalidate();return start_.phase();
    }
    if(start_.phase()!=WifiStartPhase::fresh)return start_.phase();
    // No connect has been issued. Any prior start/association/IP, overflow or
    // loss must not be consumed as evidence of a successful first start.
    if(teardown_->take_start_only()!=RawWifiRead::empty){start_.invalidate();return start_.phase();}
    return start_.request(now,deadline,exclusive_sta,initial_producers_quiescent,upstream_loss_accounted);
}
WifiStartPhase SdkWifiPreparedSession::poll_start(std::uint64_t now) noexcept {
    if(binding_!=WifiSessionBinding::bound||teardown_->phase()!=WifiTeardownPhase::fresh){
        start_.invalidate();return start_.phase();
    }
    if(start_.phase()==WifiStartPhase::fresh||start_.phase()==WifiStartPhase::failed)return start_.phase();
    auto const sample=teardown_->take_start_only();
    bool const seen=sample==RawWifiRead::notice;
    if(sample==RawWifiRead::lost||(seen&&
       (start_.phase()==WifiStartPhase::checked_mode||
        start_.phase()==WifiStartPhase::start_observed))){
        start_.invalidate();return start_.phase();
    }
    return start_.poll(now,seen);
}
WifiNetifMembership SdkWifiPreparedSession::observe_netif(std::uint64_t now) noexcept {
    // Diagnostic must never drive the start state machine into SDK start.
    if(start_.phase()!=WifiStartPhase::start_observed||
       poll_start(now)!=WifiStartPhase::start_observed)return WifiNetifMembership::unavailable;
    auto const result=sdk_wifi_netif_membership(netif_);
    // Reconcile pending local contradictions after the query.
    if(teardown_->take_start_only()!=RawWifiRead::empty){
        start_.invalidate();return WifiNetifMembership::unavailable;
    }
    if(result!=WifiNetifMembership::listed)start_.invalidate();
    return result;
}
WifiDiagnosticCheckpoint SdkWifiPreparedSession::diagnostic_checkpoint(std::uint64_t now) noexcept {
    using C=WifiDiagnosticCheckpoint;
    auto const phase=start_.phase();
    if(binding_==WifiSessionBinding::fresh&&phase==WifiStartPhase::fresh)return C::pre_init;
    if(binding_!=WifiSessionBinding::bound||teardown_->phase()!=WifiTeardownPhase::fresh||
       (phase!=WifiStartPhase::fresh&&phase!=WifiStartPhase::start_observed))return C::unavailable;
    if(teardown_->take_start_only()!=RawWifiRead::empty){
        start_.invalidate();return C::unavailable;
    }
    if(!start_.clock_not_before(now))return C::unavailable;
    return phase==WifiStartPhase::fresh?C::prepared:C::start_observed;
}
RawWifiSample SdkWifiPreparedSession::take() noexcept {
    if(binding_!=WifiSessionBinding::bound||teardown_->phase()!=WifiTeardownPhase::fresh||
       start_.phase()!=WifiStartPhase::start_observed)return {RawWifiRead::lost,{}};
    // There is no connect API in this composition yet. Do not expose any
    // association or IP notice as a valid event stream. Latch contradiction.
    if(teardown_->take_start_only()!=RawWifiRead::empty){start_.invalidate();return {RawWifiRead::lost,{}};}
    return {};
}
WifiTeardownPhase SdkWifiPreparedSession::begin(std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
    bool exclusive_sta,bool publication_revoked) noexcept {
    if(binding_!=WifiSessionBinding::bound)return WifiTeardownPhase::failed;
    start_.invalidate();
    return teardown_->begin(attempt,now,deadline,exclusive_sta,publication_revoked);
}
WifiTeardownPhase SdkWifiPreparedSession::poll(std::uint64_t now) noexcept {
    if(binding_!=WifiSessionBinding::bound)return WifiTeardownPhase::failed;
    return teardown_->poll(now);
}
WifiTeardownPhase SdkWifiPreparedSession::confirm_producers(WifiProducerReceipt r,std::uint64_t now) noexcept {
    if(binding_!=WifiSessionBinding::bound)return WifiTeardownPhase::failed;
    return teardown_->confirm_producers(r,now);
}
void SdkWifiPreparedSession::cancel() noexcept {
    start_.invalidate();
    if(binding_==WifiSessionBinding::fresh){binding_=WifiSessionBinding::unavailable;return;}
    if(binding_==WifiSessionBinding::bound)teardown_->cancel();
}
}
