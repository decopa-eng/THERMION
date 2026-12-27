#pragma once
#include <cstdint>
#include <optional>
namespace thm::candidate {
using Tick=std::uint64_t;
struct FlashTicket {
    std::uint64_t sequence{};
    constexpr bool operator==(FlashTicket const&) const noexcept=default;
};
enum class LeaseState : std::uint8_t { idle, held, draining, terminal };
enum class LeaseResult : std::uint8_t { refused, held, draining, released };
struct FlashLeasePort {
    void* context{};
    std::optional<FlashTicket> (*acquire_fn)(void*,Tick,std::optional<Tick>) noexcept{};
    LeaseResult (*check_fn)(void*,FlashTicket,std::optional<Tick>) noexcept{};
    LeaseResult (*cancel_fn)(void*,FlashTicket,std::optional<Tick>) noexcept{};
    LeaseResult (*complete_fn)(void*,FlashTicket,bool,std::optional<Tick>) noexcept{};
    [[nodiscard]] bool available() const noexcept {
        return context&&acquire_fn&&check_fn&&cancel_fn&&complete_fn;
    }
    [[nodiscard]] std::optional<FlashTicket> acquire(Tick expiry,std::optional<Tick> now) const noexcept {
        return available()?acquire_fn(context,expiry,now):std::nullopt;
    }
    [[nodiscard]] LeaseResult check(FlashTicket t,std::optional<Tick> now) const noexcept {
        return available()?check_fn(context,t,now):LeaseResult::refused;
    }
    [[nodiscard]] LeaseResult cancel(FlashTicket t,std::optional<Tick> now) const noexcept {
        return available()?cancel_fn(context,t,now):LeaseResult::refused;
    }
    [[nodiscard]] LeaseResult complete(FlashTicket t,bool quiescent,std::optional<Tick> now) const noexcept {
        return available()?complete_fn(context,t,quiescent,now):LeaseResult::refused;
    }
};
}
