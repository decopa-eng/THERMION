#include <cstdlib>
int candidate_api_fixture() noexcept;
extern "C" void app_main() {
    // Link specimen only. Never flash or execute this ELF on hardware.
    if(candidate_api_fixture()!=0)std::abort();
}
