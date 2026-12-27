#include <cstdlib>
int candidate_sodium_vectors() noexcept;
extern "C" void app_main(){
    // Isolated ELF specimen. Never flash or execute on a real device.
    if(candidate_sodium_vectors()!=0)std::abort();
}
