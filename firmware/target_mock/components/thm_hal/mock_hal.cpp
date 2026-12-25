#include "thm/mock_hal.hpp"
#include "thm/mock_board.hpp"
namespace thm {
std::optional<MockObservation> MockHal::raw(SensorRole) const noexcept {
    (void)board_.observe();return {};
}
std::optional<LocalInputEvent> MockHal::local_input() const noexcept {return {};}
MockEvidence MockHal::feedback() const noexcept {return MockEvidence::unknown;}
bool MockHal::indicator_available() const noexcept {return false;}
bool MockHal::input_available() const noexcept {return false;}
}
