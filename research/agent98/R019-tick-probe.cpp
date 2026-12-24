// Original host-only arithmetic probe. No SDK, firmware or hardware access.
#include <cstdint>
#include <cstdio>
#include <limits>
#include <array>
int main() {
    constexpr auto M = std::numeric_limits<std::uint32_t>::max();
    std::uint64_t checks=0, mismatches=0, overflow_cases=0, zero_positive=0;
    for (std::uint32_t hz=1; hz<=1000; ++hz) {
        const std::uint32_t edge=M/hz;
        const std::array<std::uint32_t,8> ms{0,1,999,1000,edge-1,edge,edge==M?M:edge+1,M};
        for (auto t: ms) {
            const std::uint32_t narrow=(t*hz)/1000u;
            const std::uint64_t product=std::uint64_t(t)*hz;
            const std::uint64_t exact=product/1000u;
            const std::uint64_t masked=(product&std::uint64_t(M))/1000u;
            if(narrow!=masked) return 1;
            ++checks;
            mismatches+=narrow!=exact;
            overflow_cases+=product>M;
            zero_positive+=t>0&&narrow==0;
        }
    }
    std::printf("{\"checks\":%llu,\"mismatches\":%llu,\"overflow_cases\":%llu,\"zero_positive\":%llu}\n",(unsigned long long)checks,(unsigned long long)mismatches,(unsigned long long)overflow_cases,(unsigned long long)zero_positive);
    for (std::uint32_t hz: {100u,1000u}) {
        const auto edge=M/hz;
        for(auto t: {1u,edge,edge+1}) {
            std::printf("%u %u %u %llu\n",hz,t,(t*hz)/1000u,(unsigned long long)(std::uint64_t(t)*hz/1000u));
        }
    }
}
