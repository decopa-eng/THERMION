// Original research fixture; deliberately no application entry point or device access.
using u32 = unsigned int;
using u64 = unsigned long long;
#ifndef RESEARCH_MASK
#define RESEARCH_MASK 0
#endif
static_assert(__cplusplus == 202302L);
static_assert(RESEARCH_MASK >= 0 && RESEARCH_MASK < 16);
extern "C" u32 seed();
extern "C" __attribute__((noinline,used)) u64 research_root(u32* p, u64* q, u32 a, u64 x, u64 y) {
    u64 result = a;
#if RESEARCH_MASK & 1
    result += x / y;
#endif
#if RESEARCH_MASK & 2
    result += __atomic_fetch_add(p, 1, __ATOMIC_SEQ_CST);
#endif
#if RESEARCH_MASK & 4
    result += __atomic_fetch_add(q, 1, __ATOMIC_SEQ_CST);
#endif
#if RESEARCH_MASK & 8
    static u32 value = seed();
    result += value;
#endif
    return result;
}
// The fixture is never executed. No claim about valid pointer or divisor inputs.
