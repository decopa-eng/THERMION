#pragma once
#include "sdk_wifi_prepared_session.hpp"
#include "sdk_resource_session.hpp"
#include <array>
namespace thm {
// One serialized boot-lifetime observation source. The owner records each
// stable boundary explicitly, before proceeding to another stage. Only
// pre-init, bound preparation and raw STA start observation are supported.
// No association, IP, default netif action success or stopped proof.
// External qualifier must establish exclusive ownership and upstream loss
// accounting for the relevant interval. False or missing means terminal loss.
// It must not mutate lifecycle state, reenter, or merely assume queue silence.
class SdkWifiDiagnosticSource final {
    SdkWifiBootPreparation& boot_;
    SdkWifiPreparedSession& wifi_;
    void* context_;
    bool (*qualified_)(void*) noexcept;
    std::array<std::uint64_t,3> times_{};
    ResourcePhaseTracker* consumer_{};
    std::uint8_t recorded_{},published_{};
    bool lost_{};
    [[nodiscard]] WifiDiagnosticCheckpoint current(std::uint64_t now) noexcept;
    static bool reconcile(void*,ResourcePhaseTracker&) noexcept;
    [[nodiscard]] bool reject() noexcept {lost_=true;return false;}
public:
    SdkWifiDiagnosticSource(SdkWifiBootPreparation& boot,SdkWifiPreparedSession& wifi,
        void* context,bool (*qualified)(void*) noexcept) noexcept:
        boot_(boot),wifi_(wifi),context_(context),qualified_(qualified){}
    SdkWifiDiagnosticSource(SdkWifiDiagnosticSource const&)=delete;
    SdkWifiDiagnosticSource& operator=(SdkWifiDiagnosticSource const&)=delete;
    [[nodiscard]] bool record_boundary() noexcept;
    void lose() noexcept {lost_=true;}
    [[nodiscard]] DiagnosticPhaseSource port() noexcept {return {this,reconcile};}
};
}
