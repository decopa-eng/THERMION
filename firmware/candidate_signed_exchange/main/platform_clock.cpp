#include "platform_clock.hpp"
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "esp_timer.h"
#else
#include <time.h>
#endif
namespace thm::qualification {
using candidate::NetworkTick;
std::optional<NetworkTick> platform_monotonic_tick() noexcept {
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    const auto now=esp_timer_get_time();
    if(now<0)return {};
    return static_cast<NetworkTick>(now);
#else
    timespec now{};
    if(clock_gettime(CLOCK_MONOTONIC,&now)!=0||now.tv_sec<0||
       now.tv_nsec<0||now.tv_nsec>=1000000000L)return {};
    constexpr NetworkTick per_second=1000000;
    const auto seconds=static_cast<NetworkTick>(now.tv_sec);
    const auto fraction=static_cast<NetworkTick>(now.tv_nsec)/1000;
    if(seconds>(std::numeric_limits<NetworkTick>::max()-fraction)/per_second)return {};
    return seconds*per_second+fraction;
#endif
}
}
