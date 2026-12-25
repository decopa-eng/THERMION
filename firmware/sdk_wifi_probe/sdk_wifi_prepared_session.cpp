#include "sdk_wifi_prepared_session.hpp"
namespace thm {
WifiSessionBinding SdkWifiPreparedSession::bind(SdkWifiBootPreparation& boot) noexcept {
    if(binding_!=WifiSessionBinding::fresh)return binding_;
    auto* netif=boot.consume();
    if(!netif)return binding_=WifiSessionBinding::unavailable;
    // Construct directly in stable storage; never move a registered callback context.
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
    if(teardown_->take().status!=RawWifiRead::empty){start_.invalidate();return start_.phase();}
    return start_.request(now,deadline,exclusive_sta,initial_producers_quiescent,upstream_loss_accounted);
}
WifiStartPhase SdkWifiPreparedSession::poll_start(std::uint64_t now) noexcept {
    if(binding_!=WifiSessionBinding::bound||teardown_->phase()!=WifiTeardownPhase::fresh){
        start_.invalidate();return start_.phase();
    }
    if(start_.phase()==WifiStartPhase::fresh||start_.phase()==WifiStartPhase::failed)return start_.phase();
    auto const sample=teardown_->take();
    bool const seen=sample.status==RawWifiRead::notice&&sample.notice.kind==RawWifiKind::sta_start;
    if(sample.status!=RawWifiRead::empty&&(!seen||
       start_.phase()==WifiStartPhase::checked_mode||
       start_.phase()==WifiStartPhase::start_observed||
       teardown_->take().status!=RawWifiRead::empty)){
        start_.invalidate();return start_.phase();
    }
    return start_.poll(now,seen);
}
RawWifiSample SdkWifiPreparedSession::take() noexcept {
    if(binding_!=WifiSessionBinding::bound||teardown_->phase()!=WifiTeardownPhase::fresh||
       start_.phase()!=WifiStartPhase::start_observed)return {RawWifiRead::lost,{}};
    // There is no connect API in this composition yet. Do not expose any
    // association or IP notice as a valid event stream. Latch contradiction.
    if(teardown_->take().status!=RawWifiRead::empty){start_.invalidate();return {RawWifiRead::lost,{}};}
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
