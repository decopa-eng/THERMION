#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace thm {
enum class WifiHandlerLane : std::uint8_t { wifi, ip };
enum class WifiRegistrationPhase : std::uint8_t { fresh, attached, closed, quarantined };
struct WifiAttachReceipt {
    bool success{};
    void* handle{};
};
// One serialized control task, non-reentrant operations. add() returns a
// non-null unique handle on success, null on a known no-effect failure.
// Contradictory receipts and failed removal are permanent uncertainty.
// close() never asserts producer drain or permission to destroy/rearm.
class WifiRegistration final {
    std::array<void*,2> handles_{};
    WifiRegistrationPhase phase_{WifiRegistrationPhase::fresh};
    std::uint8_t uncertain_lanes_{};
    void mark_uncertain(std::size_t i) noexcept {
        uncertain_lanes_=static_cast<std::uint8_t>(uncertain_lanes_|(1U<<i));
    }
    static constexpr std::array lanes_{WifiHandlerLane::wifi,WifiHandlerLane::ip};
    template<class Ops> void remove_known(Ops& ops) noexcept {
        // Reverse acquisition order. Never retry a failed removal using a
        // potentially invalid handle. Keep the uncertainty permanently.
        for(std::size_t i=handles_.size();i>0;--i){
            auto& handle=handles_[i-1];
            if(!handle)continue;
            if(!ops.remove(lanes_[i-1],handle))mark_uncertain(i-1);
            handle=nullptr;
        }
        phase_=uncertain_lanes_?WifiRegistrationPhase::quarantined:WifiRegistrationPhase::closed;
    }
public:
    WifiRegistration() noexcept=default;
    WifiRegistration(WifiRegistration const&)=delete;
    WifiRegistration& operator=(WifiRegistration const&)=delete;
    [[nodiscard]] WifiRegistrationPhase phase() const noexcept {return phase_;}
    // Bit 0: Wi-Fi, bit 1: IP; diagnostic uncertainty, never release authority.
    [[nodiscard]] std::uint8_t uncertain_lanes() const noexcept {return uncertain_lanes_;}
    template<class Ops> [[nodiscard]] WifiRegistrationPhase attach(Ops& ops) noexcept {
        if(phase_!=WifiRegistrationPhase::fresh)return phase_;
        for(std::size_t i=0;i<lanes_.size();++i){
            auto const r=ops.add(lanes_[i]);
            if(!r.success||!r.handle||(i!=0&&r.handle==handles_[0])){
                // Never pass an unverified handle to the SDK. If two
                // successful registrations alias, even the first is ambiguous.
                if(i!=0&&r.handle&&r.handle==handles_[0]){
                    handles_[0]=nullptr;mark_uncertain(0);
                }
                if(r.success||r.handle)mark_uncertain(i);
                ops.retire();remove_known(ops);return phase_;
            }
            handles_[i]=r.handle;
        }
        phase_=WifiRegistrationPhase::attached;return phase_;
    }
    template<class Ops> [[nodiscard]] WifiRegistrationPhase close(Ops& ops) noexcept {
        if(phase_==WifiRegistrationPhase::closed||phase_==WifiRegistrationPhase::quarantined)return phase_;
        ops.retire();remove_known(ops);return phase_;
    }
};
}
