#include <cstdlib>
int candidate_signed_fixture() noexcept;
extern "C" void app_main(){
    // Link-only specimen, never flash or run on real hardware.
    if(candidate_signed_fixture()!=0)std::abort();
}
