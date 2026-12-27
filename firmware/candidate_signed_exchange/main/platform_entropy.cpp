#include "platform_entropy.hpp"
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "esp_random.h"
#else
#include <sys/random.h>
#endif
namespace thm::qualification {
ChallengeEntropyPort PlatformEntropy::port() noexcept {
    return {this,[](void* p,ChallengeEntropy& out) noexcept{
        return static_cast<PlatformEntropy*>(p)->fill(out);
    }};
}
bool PlatformEntropy::fill(ChallengeEntropy& out) noexcept {
    out.fill(0);
    // An authority callback may have access to caller-owned output storage.
    // Clear it again on every unsuccessful exit, after all callbacks.
    struct OutputGuard {
        ChallengeEntropy& output;
        bool success{};
        ~OutputGuard(){if(!success)sodium_memzero(output.data(),output.size());}
    } result{out};
    if(busy_||retired_)return false;
    busy_=true;
    struct Reset{bool& busy;~Reset(){busy=false;}} reset{busy_};
    // On ESP the SDK does not report whether continuous physical entropy
    // is enabled. No automatic ADC/RF manipulation or pseudorandom fallback.
#ifdef ESP_PLATFORM
    if(!authority_.context||!authority_.generation){retired_=true;return false;}
#endif
    const bool guarded=authority_.context&&authority_.generation;
    if(!guarded&&(authority_.context||authority_.generation)){retired_=true;return false;}
    const auto generation=guarded?authority_.generation(authority_.context):std::uint64_t{1};
    if(!generation||(bound_&&generation!=bound_)){retired_=true;return false;}
    bound_=generation;
    ChallengeEntropy sample{};
#ifdef ESP_PLATFORM
    esp_fill_random(sample.data(),sample.size());
    const bool complete=true;
#else
    const auto count=getrandom(sample.data(),sample.size(),GRND_NONBLOCK);
    const bool complete=count>=0&&static_cast<std::size_t>(count)==sample.size();
#endif
    const bool unchanged=!guarded||authority_.generation(authority_.context)==generation;
    bool nonzero=false;for(auto b:sample)if(b)nonzero=true;
    if(!complete||!unchanged||!nonzero){
        sodium_memzero(sample.data(),sample.size());retired_=true;return false;
    }
    out=sample;sodium_memzero(sample.data(),sample.size());result.success=true;return true;
}
}
