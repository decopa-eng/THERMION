#pragma once
#include "sdk_wifi_inbox.hpp"
#include "thm/wifi_registration.hpp"
namespace thm {
// Registration-only witness for an externally owned default event loop.
// Call attach/close/take from ONE control task outside SDK callbacks;
// SDK registration/removal may wait on the loop mutex. Never call from
// a thermal-control, safety/output or other deadline-critical task;
// caller owns loop/netif lifetime and must retain this nonmoving object
// through independent producer stop, unregister and quiescence evidence.
// No automatic destructor teardown, restart, radio operation or link token.
class SdkWifiRegistration final {
    SdkWifiInbox inbox_;
    WifiRegistration registration_{};
    bool const valid_;
    struct Ops {
        SdkWifiInbox& inbox;
        [[nodiscard]] WifiAttachReceipt add(WifiHandlerLane lane) noexcept;
        [[nodiscard]] bool remove(WifiHandlerLane lane,void* handle) noexcept;
        void retire() noexcept {inbox.retire();}
    };
public:
    explicit SdkWifiRegistration(esp_netif_t* expected) noexcept:inbox_(expected),valid_(expected!=nullptr){}
    SdkWifiRegistration(SdkWifiRegistration const&)=delete;
    SdkWifiRegistration& operator=(SdkWifiRegistration const&)=delete;
    [[nodiscard]] WifiRegistrationPhase attach() noexcept;
    [[nodiscard]] WifiRegistrationPhase close() noexcept;
    [[nodiscard]] RawWifiSample take() noexcept;
    [[nodiscard]] RawWifiRead take_start_only() noexcept;
    [[nodiscard]] WifiRegistrationPhase phase() const noexcept {return registration_.phase();}
    [[nodiscard]] std::uint8_t uncertain_lanes() const noexcept {return registration_.uncertain_lanes();}
};
}
