// Original host-only floating-point predicate probe; no device or actuator logic.
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
using U = std::uint32_t;
constexpr bool bit_finite(U b) { return (b & 0x7f800000u)!=0x7f800000u; }
constexpr bool bit_interval(U b) { return (b & 0x7fffffffu)<=0x3f800000u; }
constexpr bool bit_i32(U b) {
    const U m=b&0x7fffffffu;
    return (b>>31) ? m<=0x4f000000u : m<0x4f000000u;
}
__attribute__((noinline)) std::array<bool,5> predicates(float x) {
    return {std::isfinite(x), !(x < -1.0f || x > 1.0f),
            x >= -1.0f && x <= 1.0f,
            std::isfinite(x) && !(x < -1.0f || x > 1.0f),
            static_cast<double>(x)>=-2147483648.0 && static_cast<double>(x)<2147483648.0};
}
int main() {
    constexpr std::array<U,7> fractions{0,1,2,0x3fffff,0x400000,0x7ffffe,0x7fffff};
    std::array<unsigned,5> fp{},fn{};
    std::array<U,5> witness_fp{},witness_fn{};
    unsigned n=0, nonfinite=0, eligible=0, i32=0;
    auto run=[&](U bits) {
        volatile U input=bits;
        const U b=input;
        const auto got=predicates(std::bit_cast<float>(b));
        const std::array<bool,5> expected{bit_finite(b),bit_interval(b),bit_interval(b),bit_interval(b),bit_i32(b)};
        ++n; nonfinite+=!expected[0]; eligible+=expected[1]; i32+=expected[4];
        for(unsigned i=0;i<got.size();++i) {
            if(got[i]&&!expected[i]) { if(!fp[i]) witness_fp[i]=b; ++fp[i]; }
            if(!got[i]&&expected[i]) { if(!fn[i]) witness_fn[i]=b; ++fn[i]; }
        }
    };
    for(U sign=0;sign<2;++sign) for(U exp=0;exp<256;++exp)
        for(U frac:fractions) run((sign<<31)|(exp<<23)|frac);
    std::printf("{\"cases\":%u,\"nonfinite\":%u,\"interval_eligible\":%u,\"i32_eligible\":%u,\"predicates\":[",n,nonfinite,eligible,i32);
    for(unsigned i=0;i<fp.size();++i) {
        std::printf("%s{\"false_accept\":%u,\"false_reject\":%u,\"first_false_accept\":\"%08x\",\"first_false_reject\":\"%08x\"}",i?",":"",fp[i],fn[i],witness_fp[i],witness_fn[i]);
    }
    std::puts("]}");
}
