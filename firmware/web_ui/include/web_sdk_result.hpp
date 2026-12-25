#pragma once
#include "web_provider.hpp"
namespace thm {
// Pure result mapping for a future qualified ESP-IDF HTTPD raw backend.
// Does not invoke SDK functions, establish ownership, prove a write is
// nonblocking, or establish live authorization/deadlines. A positive result
// is locally reported acceptance only, not peer delivery.
inline constexpr unsigned web_sdk_result_revision=1;
[[nodiscard]] constexpr WebRawWrite classify_httpd_send(int result,std::size_t requested) noexcept {
    // The preview bridge only offers nonempty headers or body chunks <=512.
    // Zero/negative results (including timeout) cannot prove no progress.
    if(!requested||requested>512U||result<=0)return {};
    auto const accepted=static_cast<std::size_t>(result);
    if(accepted>requested)return {};
    return {WebRawOutcome::accepted,accepted};
}
// ESP_OK (0, checked against the pinned SDK) means initiation only.
// The SDK's asynchronous close API never witnesses actual release.
[[nodiscard]] constexpr WebProviderRelease classify_httpd_trigger_close(int result) noexcept {
    return result==0?WebProviderRelease::deferred:WebProviderRelease::failed;
}
}
