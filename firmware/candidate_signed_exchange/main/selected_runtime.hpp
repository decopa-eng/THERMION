#pragma once
#include "network_owner_loop.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// First selected runtime profile: deliberately no board configuration,
// persisted credential, storage, radio, sensor or output provider. The
// narrow facade cannot start a network operation or grant physical I/O.
// Do not use the empty Wi-Fi configuration as a product admission.
class SelectedRuntimeRoot final {
    CandidateApplication root_{{},{},0,1};
public:
    SelectedRuntimeRoot() noexcept=default;
    SelectedRuntimeRoot(SelectedRuntimeRoot const&)=delete;
    SelectedRuntimeRoot& operator=(SelectedRuntimeRoot const&)=delete;
    [[nodiscard]] CandidateNetworkTurn poll_network_turn() noexcept{return root_.poll_network_turn();}
    [[nodiscard]] thm::LocalStopStatus local_stop() noexcept{return root_.local_stop();}
    [[nodiscard]] CandidateLocalDisplay local_dashboard() noexcept{return root_.local_dashboard();}
    void close() noexcept{root_.close();}
    [[nodiscard]] bool inhibited() const noexcept {
        const auto mode=root_.mode();
        return mode.stop_asserted()&&!mode.ready&&!root_.running()&&!root_.active();
    }
};
// Scope check for the selected profile only, not a product safety
// interlock. No unknown provider may be presented as a working one.
[[nodiscard]] inline bool selected_runtime_event_ok(NetworkOwnerEventResult const& event) noexcept {
    if(event.network.wake)return false;
    if(event.stop)return *event.stop==thm::LocalStopStatus::delivered_mock&&
        event.network.state==NetworkLoopState::invalid&&!event.display&&!event.network.turn;
    if(event.display)return event.network.state==NetworkLoopState::waiting&&!event.network.turn&&
        !event.display->enabled&&!event.display->printer.provider&&!event.display->printer.activity&&
        !event.display->printer.progress_permille;
    if(event.network.state==NetworkLoopState::waiting)return !event.network.turn;
    if(event.network.state!=NetworkLoopState::serviced||!event.network.turn)return false;
    const auto& turn=*event.network.turn;
    return turn.wifi==WifiConnectionState::unconfigured&&!turn.service_running&&!turn.service_active&&
        !turn.signed_exchange&&!turn.printer_http&&!turn.cleanup_deadline
#ifdef ESP_PLATFORM
        &&!turn.periodic&&!turn.next_periodic_tick
#endif
        ;
}
enum class SelectedBootStatus : std::uint8_t {
    ready, stop_post_failed, stop_not_observed, display_post_failed,
    initial_turn_invalid, presentation_invalid
};
// The actual firmware and host/SDK qualification call the same bounded
// startup sequence. Post must accept only local STOP/display bits; Next
// must be a nonblocking notification dispatch, not an indefinite wait.
// Exactly three dispatches on success. No automatic restart or retry.
template<class Post,class Next>
[[nodiscard]] SelectedBootStatus selected_runtime_boot(SelectedRuntimeRoot& root,
    Post&& post,Next&& next) noexcept {
    using B=SelectedBootStatus;
    auto refuse=[&](B reason) noexcept {root.close();return reason;};
    if(!post(owner_stop_bit))return refuse(B::stop_post_failed);
    {
        const auto event=next();
        if(!event.stop||!selected_runtime_event_ok(event)||!root.inhibited())
            return refuse(B::stop_not_observed);
    }
    if(!post(owner_display_bit))return refuse(B::display_post_failed);
    {
        const auto event=next();
        if(!event.network.turn||!selected_runtime_event_ok(event)||!root.inhibited())
            return refuse(B::initial_turn_invalid);
    }
    {
        const auto event=next();
        if(!event.display||!selected_runtime_event_ok(event)||!root.inhibited())
            return refuse(B::presentation_invalid);
    }
    return B::ready;
}
// Constant, credential-free diagnostic disposition; no measured
// temperature, physical output or actual network state is inferred.
inline constexpr char selected_runtime_boot_report[]=
    "THERMION_SELECTED_RUNTIME INHIBITED_UNCONFIGURED board=unqualified "
    "sensor=unavailable heater=unobserved fan=unobserved wifi=unconfigured "
    "display=disabled physical_acceptance=not_verified";
}
#endif
