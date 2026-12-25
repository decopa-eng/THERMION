#include "thm/foundation.hpp"
#include <cstdlib>
extern "C" void app_main() {
    // Link-only fixture; not authorized to execute on any device.
    if (thm::run_foundation_smoke() != 0) std::abort();
}
