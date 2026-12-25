#include <cstdlib>
int unavailable_composition() noexcept;
extern "C" void app_main() {
    // Link-only. No permission to execute or flash the resulting ELF.
    if(unavailable_composition()!=0) std::abort();
}
