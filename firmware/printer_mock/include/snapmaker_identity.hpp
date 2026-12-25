#pragma once
#include <cstdint>

namespace thm::printer_mock {
// Fixture family inventory, not an identity discovery or trust mechanism.
enum class SnapmakerFamily : std::uint8_t { unknown, u1, original, sm2, artisan, j1 };
}
