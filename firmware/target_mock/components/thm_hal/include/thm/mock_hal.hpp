#pragma once
#include "thm/sensor_contracts.hpp"
#include "thm/local_ui_contracts.hpp"
namespace thm {
class MockBoard;
// Unavailable target mock provider. No GPIO, ADC, indicator or actuator API.
class MockHal final {
    MockBoard const& board_;
public:
    explicit MockHal(MockBoard const& board) noexcept:board_(board){}
    // The borrowed board must outlive this provider; reject temporary owners.
    MockHal(MockBoard const&&)=delete;
    [[nodiscard]] std::optional<MockObservation> raw(SensorRole role) const noexcept;
    [[nodiscard]] std::optional<LocalInputEvent> local_input() const noexcept;
    [[nodiscard]] MockEvidence feedback() const noexcept;
    [[nodiscard]] bool indicator_available() const noexcept;
    [[nodiscard]] bool input_available() const noexcept;
};
}
