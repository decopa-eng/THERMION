#pragma once
#include "platform_clock.hpp"
#include <cstdint>
namespace thm::qualification {
// Reserved owner-task notification bits; producers set bits, never send
// commands or authority through the Wi-Fi event queue.
inline constexpr std::uint32_t owner_work_bit=1U;
inline constexpr std::uint32_t owner_stop_bit=2U;
// Explicit local presentation request, not a network work request.
inline constexpr std::uint32_t owner_display_bit=4U;
// Trusted local input stream loss, distinct from ordinary STOP. It retires
// the owner and dominates all coalesced work; never a network peer event.
inline constexpr std::uint32_t owner_input_loss_bit=8U;
// Owner-local status identity is staged in the serialized dispatcher;
// this bit alone has no request identity or admission authority.
inline constexpr std::uint32_t owner_status_read_bit=32U;
inline constexpr std::uint32_t owner_notification_mask=owner_work_bit|owner_stop_bit|
    owner_display_bit|owner_input_loss_bit|owner_status_read_bit;
// Keep the finite conversion within its uint32_t arithmetic domain and
// strictly below the SDK's actual indefinite sentinel. Narrow only after
// subtracting in the wide domain; a 64-bit sentinel must not wrap.
[[nodiscard]] constexpr std::uint32_t owner_finite_tick_cap(std::uint64_t indefinite) noexcept {
    if(!indefinite)return 0;
    const auto last=indefinite-1U;
    return last>UINT32_MAX?UINT32_MAX:static_cast<std::uint32_t>(last);
}
// Finite waits round up to avoid spinning for a sub-tick remainder.
// Saturate BEFORE arithmetic can overflow and never use the indefinite
// RTOS sentinel for a finite deadline. A deadline is not a guarantee of
// task scheduling latency: every subsequent owner turn rechecks time.
[[nodiscard]] constexpr std::uint32_t owner_wait_ticks(candidate::NetworkTick now,
    candidate::NetworkTick deadline,std::uint32_t hz,std::uint32_t finite_max) noexcept {
    if(!hz||!finite_max||deadline<=now)return 0;
    constexpr candidate::NetworkTick second=1000000;
    const auto delta=deadline-now,whole=delta/second;
    if(whole>finite_max/hz)return finite_max;
    const auto integer=whole*hz;
    const auto fractional=((delta%second)*hz+second-1)/second;
    return integer+fractional>=finite_max?finite_max:static_cast<std::uint32_t>(integer+fractional);
}
}
