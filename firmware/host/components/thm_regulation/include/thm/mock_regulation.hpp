#pragma once
#include "thm/regulation_contracts.hpp"
namespace thm {
class MockRegulation final {
    NumericMockConfig config_;
    bool configured_{};
    bool clock_fault_{};
    std::optional<Tick> last_now_{};
    std::optional<Tick> last_step_{};
    std::optional<std::uint64_t> generation_{};
    std::int64_t integral_{};
    void reset_state() noexcept;
public:
    explicit MockRegulation(NumericMockConfig c) noexcept;
    MockRegulation(MockRegulation const&)=delete;
    MockRegulation& operator=(MockRegulation const&)=delete;
    [[nodiscard]] NumericMockResult evaluate(NumericMockInput const& input) noexcept;
};
}
