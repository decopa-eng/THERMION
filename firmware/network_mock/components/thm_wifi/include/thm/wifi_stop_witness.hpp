#pragma once
#include <cstdint>
namespace thm {
enum class WifiStopPhase : std::uint8_t { fresh, waiting, observed_down, failed };
enum class WifiDhcpObservation : std::uint8_t { unknown, initial, started, stopped };
// One serialized control task; ops must own the STA driver exclusively
// throughout the operation, not merely at the instant of mode inspection.
// This is a stop-request and negative-state witness, NOT a producer drain
// proof, callback lifetime proof, release receipt or permission to restart.
// Time arguments bound caller-observed progress, not SDK call duration.
class WifiStopWitness final {
    std::uint64_t last_{},deadline_{};
    WifiStopPhase phase_{WifiStopPhase::fresh};
public:
    WifiStopWitness() noexcept=default;
    WifiStopWitness(WifiStopWitness const&)=delete;
    WifiStopWitness& operator=(WifiStopWitness const&)=delete;
    [[nodiscard]] WifiStopPhase phase() const noexcept {return phase_;}
    template<class Ops> [[nodiscard]] WifiStopPhase request(Ops& ops,
        std::uint64_t now,std::uint64_t deadline,bool exclusive_sta_owner) noexcept {
        if(phase_!=WifiStopPhase::fresh)return phase_;
        if(!exclusive_sta_owner||deadline<=now||!ops.sta_only()||!ops.stop()){
            phase_=WifiStopPhase::failed;return phase_;
        }
        last_=now;deadline_=deadline;phase_=WifiStopPhase::waiting;return phase_;
    }
    template<class Ops> [[nodiscard]] WifiStopPhase poll(Ops& ops,std::uint64_t now) noexcept {
        if(phase_!=WifiStopPhase::waiting)return phase_;
        if(now<last_||now>=deadline_){phase_=WifiStopPhase::failed;return phase_;}
        last_=now;
        // Require interface down on both sides of DHCP observation. INIT
        // is a valid stopped observation after normal ESP-NETIF teardown.
        if(!ops.netif_down())return phase_;
        auto const dhcp=ops.dhcp();
        if(dhcp==WifiDhcpObservation::unknown){phase_=WifiStopPhase::failed;return phase_;}
        if(dhcp!=WifiDhcpObservation::initial&&dhcp!=WifiDhcpObservation::stopped){
            if(dhcp!=WifiDhcpObservation::started)phase_=WifiStopPhase::failed;
            return phase_;
        }
        if(ops.netif_down())phase_=WifiStopPhase::observed_down;
        return phase_;
    }
    void cancel() noexcept {
        if(phase_==WifiStopPhase::fresh||phase_==WifiStopPhase::waiting)phase_=WifiStopPhase::failed;
    }
};
}
