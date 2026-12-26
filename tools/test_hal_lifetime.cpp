// Compile-time lifetime boundary of the actual unavailable HAL.
#include "thm/mock_board.hpp"
#include "thm/mock_hal.hpp"
#include <type_traits>
using namespace thm;
static_assert(std::is_constructible_v<MockHal, MockBoard&>);
static_assert(std::is_constructible_v<MockHal, MockBoard const&>);
static_assert(!std::is_constructible_v<MockHal, MockBoard&&>);
static_assert(!std::is_constructible_v<MockHal, MockBoard const&&>);
