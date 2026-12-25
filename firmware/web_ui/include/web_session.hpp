#pragma once
#include "web_provider.hpp"
#include <array>
#include <limits>
namespace thm {
// Host-only serialized ledger, one response per connection (Connection: close).
// Capacity is selected by the owner, not a product default. No sockets or
// SDK calls. One ledger per authority domain; it must outlive delayed events.
// Recreating it requires proof of quiescence or a preserved generation
// high-water mark. Backend must authenticate closure and drain observations;
// a numeric fd or queued close result alone is never evidence.
inline constexpr unsigned web_session_revision=2;
struct WebSessionLease {
    int fd{-1};
    WebTransferScope scope{};
    constexpr bool operator==(WebSessionLease const&) const noexcept=default;
    [[nodiscard]] constexpr bool valid() const noexcept {
        return fd>=0&&scope.connection!=0&&scope.request!=0;
    }
};
enum class WebSessionPhase : std::uint8_t {
    absent,active,close_requested,awaiting_close,quarantined,closed_waiting_drain,
    awaiting_handler_teardown,teardown_entered
};
template<std::size_t Capacity>
class WebSessionLedger final {
    static_assert(Capacity>0);
    struct Slot {
        WebSessionLease lease{};
        WebSessionPhase phase{WebSessionPhase::absent};
    };
    std::array<Slot,Capacity> slots_{};
    std::uint64_t last_issued_;
    [[nodiscard]] constexpr Slot* find(WebSessionLease lease) noexcept {
        if(!lease.valid())return nullptr;
        for(auto& slot:slots_)
            if(slot.phase!=WebSessionPhase::absent&&slot.lease==lease)return &slot;
        return nullptr;
    }
public:
    explicit constexpr WebSessionLedger(std::uint64_t last_issued=0) noexcept : last_issued_(last_issued) {}
    WebSessionLedger(WebSessionLedger const&)=delete;
    WebSessionLedger& operator=(WebSessionLedger const&)=delete;
    WebSessionLedger(WebSessionLedger&&)=delete;
    WebSessionLedger& operator=(WebSessionLedger&&)=delete;
    [[nodiscard]] constexpr std::uint64_t high_water() const noexcept {return last_issued_;}
    [[nodiscard]] constexpr WebSessionPhase phase(WebSessionLease lease) const noexcept {
        if(lease.valid())for(auto const& slot:slots_)
            if(slot.phase!=WebSessionPhase::absent&&slot.lease==lease)return slot.phase;
        return WebSessionPhase::absent;
    }
    [[nodiscard]] constexpr bool live(WebSessionLease lease) const noexcept {
        return phase(lease)==WebSessionPhase::active;
    }
    [[nodiscard]] constexpr WebSessionLease claim(int fd) noexcept {
        if(fd<0||last_issued_==std::numeric_limits<std::uint64_t>::max())return {};
        Slot* free=nullptr;
        for(auto& slot:slots_){
            if(slot.phase==WebSessionPhase::absent){if(!free)free=&slot;}
            else if(slot.lease.fd==fd)return {};
        }
        if(!free)return {};
        ++last_issued_;
        // Both identifiers are unique in this one-request-per-connection model.
        free->lease={fd,{last_issued_,last_issued_}};
        free->phase=WebSessionPhase::active;
        return free->lease;
    }
    // Must succeed before backend requests close. No second initiation.
    [[nodiscard]] constexpr bool begin_close(WebSessionLease lease) noexcept {
        auto* slot=find(lease);
        if(!slot||slot->phase!=WebSessionPhase::active)return false;
        slot->phase=WebSessionPhase::close_requested;return true;
    }
    // Preferred synchronous handler path: revoke the lease before returning
    // a non-success status to the SDK. Do not queue a close or close the fd
    // directly. This marks intent, not observed handler return or closure.
    [[nodiscard]] constexpr bool begin_handler_exit(WebSessionLease lease) noexcept {
        auto* slot=find(lease);
        if(!slot||slot->phase!=WebSessionPhase::active)return false;
        slot->phase=WebSessionPhase::awaiting_handler_teardown;return true;
    }
    // A close callback starts teardown before SDK context cleanup and slot
    // retirement. Never infer closure or drained work from callback entry.
    [[nodiscard]] constexpr bool observe_teardown_entered(WebSessionLease lease) noexcept {
        auto* slot=find(lease);
        if(!slot||slot->phase==WebSessionPhase::teardown_entered||
           slot->phase==WebSessionPhase::closed_waiting_drain)return false;
        slot->phase=WebSessionPhase::teardown_entered;return true;
    }
    // Only the async SDK initiation result is recorded here. Even a claimed
    // confirmed result is not an authenticated observed closure.
    [[nodiscard]] constexpr bool record_close_result(WebSessionLease lease,WebProviderRelease result) noexcept {
        auto* slot=find(lease);
        if(!slot||slot->phase!=WebSessionPhase::close_requested)return false;
        slot->phase=result==WebProviderRelease::deferred?WebSessionPhase::awaiting_close:WebSessionPhase::quarantined;
        return true;
    }
    // Backend-authenticated actual closure (including peer disconnect).
    // The matching generation must come from the originating session, not
    // from lookup of the current numeric descriptor.
    [[nodiscard]] constexpr bool observe_closed(WebSessionLease lease) noexcept {
        auto* slot=find(lease);
        if(!slot||slot->phase==WebSessionPhase::closed_waiting_drain)return false;
        slot->phase=WebSessionPhase::closed_waiting_drain;return true;
    }
    // Separate backend proof that all queued fd/SDK-slot work and old callbacks
    // are drained or invalidated; only now may the descriptor be claimed.
    [[nodiscard]] constexpr bool observe_drained(WebSessionLease lease) noexcept {
        auto* slot=find(lease);
        if(!slot||slot->phase!=WebSessionPhase::closed_waiting_drain)return false;
        *slot=Slot{};return true;
    }
};
}
