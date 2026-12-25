#include "sdk_wifi_teardown.hpp"
namespace thm {
bool SdkWifiTeardown::Ops::handlers_attached() noexcept {
    return self.registration_.phase()==WifiRegistrationPhase::attached;
}
WifiRegistrationPhase SdkWifiTeardown::Ops::close_handlers() noexcept {return self.registration_.close();}
WifiStopPhase SdkWifiTeardown::Ops::request_stop(std::uint64_t now,std::uint64_t deadline) noexcept {
    return self.stop_.request(now,deadline,true);
}
WifiStopPhase SdkWifiTeardown::Ops::poll_stop(std::uint64_t now) noexcept {return self.stop_.poll(now);}
WifiFencePhase SdkWifiTeardown::Ops::begin_marker(std::uint64_t now,std::uint64_t deadline) noexcept {
    return self.drain_.begin(now,deadline,true,true);
}
WifiFencePhase SdkWifiTeardown::Ops::poll_marker(std::uint64_t now) noexcept {return self.drain_.poll(now);}
bool SdkWifiTeardown::Ops::close_marker() noexcept {return self.drain_.close();}
WifiRegistrationPhase SdkWifiTeardown::attach() noexcept {
    if(state_.phase()!=WifiTeardownPhase::fresh)return registration_.phase();
    return registration_.attach();
}
RawWifiRead SdkWifiTeardown::take_start_only() noexcept {
    if(state_.phase()!=WifiTeardownPhase::fresh)return RawWifiRead::lost;
    return registration_.take_start_only();
}
RawWifiSample SdkWifiTeardown::take() noexcept {
    if(state_.phase()!=WifiTeardownPhase::fresh)return {RawWifiRead::lost,{}};
    return registration_.take();
}
WifiTeardownPhase SdkWifiTeardown::begin(std::uint64_t attempt,std::uint64_t now,std::uint64_t deadline,
    bool exclusive_sta,bool publication_revoked) noexcept {
    Ops ops{*this};return state_.begin(ops,attempt,now,deadline,exclusive_sta,publication_revoked);
}
WifiTeardownPhase SdkWifiTeardown::poll(std::uint64_t now) noexcept {
    Ops ops{*this};return state_.poll(ops,now);
}
WifiTeardownPhase SdkWifiTeardown::confirm_producers(WifiProducerReceipt r,std::uint64_t now) noexcept {
    Ops ops{*this};return state_.confirm_producers(ops,r,now);
}
void SdkWifiTeardown::cancel() noexcept {Ops ops{*this};state_.cancel(ops);}
}
