#include <cstdlib>
int candidate_advisory_fixture() noexcept;
extern "C" void app_main() {
    // Isolated ELF link specimen. No hardware, SDK Wi-Fi or output access.
    // Never flash or run this link specimen on a device.
    if(candidate_advisory_fixture()!=0) std::abort();
}
