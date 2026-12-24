// Original nondeployable C++23 object-only TLS witness. No OEM code.
#include <cstdint>
static_assert(__cplusplus == 202302L);
#ifndef PROFILE
#error PROFILE required
#endif
#if PROFILE == 0
volatile std::uint32_t witness_global = 0x12345678u;
extern "C" __attribute__((used,noinline)) std::uint32_t witness() { return witness_global; }
#elif PROFILE == 1
thread_local volatile std::uint32_t witness_zero;
extern "C" __attribute__((used,noinline)) std::uint32_t witness() { const auto next = witness_zero + 1u; witness_zero = next; return next; }
#elif PROFILE == 2
constinit thread_local volatile std::uint32_t witness_initialized = 0x12345678u;
extern "C" __attribute__((used,noinline)) std::uint32_t witness() { return witness_initialized; }
#elif PROFILE == 3
thread_local volatile std::uint32_t witness_zero;
constinit thread_local volatile std::uint32_t witness_initialized = 0x12345678u;
extern "C" __attribute__((used,noinline)) std::uint32_t witness() { return witness_zero + witness_initialized; }
#elif PROFILE == 4
extern "C" std::uint32_t witness_seed();
extern "C" void witness_sink(std::uint32_t);
struct Witness {
    std::uint32_t value;
    Witness() : value(witness_seed()) {}
    ~Witness() { witness_sink(value); }
};
thread_local Witness witness_dynamic;
extern "C" __attribute__((used,noinline)) std::uint32_t witness() { return witness_dynamic.value; }
#else
#error Unknown profile
#endif
