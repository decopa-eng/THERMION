#include "platform_entropy.hpp"
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "esp_random.h"
#else
#include <sys/random.h>
#endif
namespace thm::qualification {
namespace {
struct Busy {
    bool& flag;
    explicit Busy(bool& f) noexcept:flag(f){flag=true;}
    ~Busy(){flag=false;}
};
}
std::uint64_t PlatformEntropy::bind_lease() noexcept {
    // SDK configuration alone does not establish physical entropy.
    // No automatic ADC/RF manipulation or pseudorandom fallback.
    if(!configured()){retired_=true;return 0;}
    const auto generation=authority_.generation?
        authority_.generation(authority_.context):std::uint64_t{1};
    if(!generation||(bound_&&generation!=bound_)){retired_=true;return 0;}
    bound_=generation;
    return generation;
}
bool PlatformEntropy::observe_lease() noexcept {
    if(busy_||retired_)return false;
    Busy busy(busy_);
    return bind_lease()!=0;
}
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
    Busy busy(busy_);
    const auto generation=bind_lease();
    if(!generation)return false;
    const bool guarded=authority_.generation!=nullptr;
    ChallengeEntropy sample{};
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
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
