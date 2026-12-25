// Original public-SDK feasibility fixture. No device-specific I/O or control.
#include <cstdlib>
#include <cstring>
#include "sdkconfig.h"
static_assert(__cplusplus == 202302L);
#if !defined(CONFIG_LIBC_PICOLIBC) && !defined(CONFIG_LIBC_NEWLIB)
#error Expected explicit libc selection
#endif
namespace { volatile unsigned long result_sink = 0; }
extern "C" __attribute__((noinline)) unsigned long wf03_probe(const char* input) {
    char* end = nullptr;
    return std::strtoul(input, &end, 10) + std::strlen(input);
}
extern "C" void app_main() {
    result_sink = wf03_probe("12345");
}
