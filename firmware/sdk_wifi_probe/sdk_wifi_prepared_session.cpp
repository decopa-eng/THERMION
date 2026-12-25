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
RawWifiSample SdkWifiPreparedSession::take() noexcept {
    if(binding_!=WifiSessionBinding::bound)return {RawWifiRead::lost,{}};
    return teardown_->take();
}
WifiTeardownPhase SdkWifiPreparedSession::begin(std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
    bool exclusive_sta,bool publication_revoked) noexcept {
    if(binding_!=WifiSessionBinding::bound)return WifiTeardownPhase::failed;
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
    if(binding_==WifiSessionBinding::fresh){binding_=WifiSessionBinding::unavailable;return;}
    if(binding_==WifiSessionBinding::bound)teardown_->cancel();
}
}
