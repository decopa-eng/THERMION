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
    std::optional<std::int32_t> reference_{};
    void reset_state() noexcept;
public:
    explicit MockRegulation(NumericMockConfig c) noexcept;
    MockRegulation(MockRegulation const&)=delete;
    MockRegulation& operator=(MockRegulation const&)=delete;
    [[nodiscard]] NumericMockResult evaluate(NumericMockInput const& input) noexcept;
};
// Host-only consumer-side validation. A gate result cannot represent a permit;
// this boundary cannot execute the counterfactual arithmetic acceptance path.
class MockRegulationBoundary final {
    struct Watermark {std::uint64_t sequence{},cohort{}; Tick observed_at{};};
    NumericSnapshotConfig config_;
    MockRegulation numeric_;
    bool configured_{};
    bool clock_fault_{};
    std::optional<Tick> last_now_{};
    std::optional<std::uint64_t> generation_{};
    std::array<std::optional<Watermark>,2> consumed_{};
public:
    explicit MockRegulationBoundary(NumericSnapshotConfig c) noexcept;
    MockRegulationBoundary(MockRegulationBoundary const&)=delete;
    MockRegulationBoundary& operator=(MockRegulationBoundary const&)=delete;
    [[nodiscard]] NumericBoundaryResult evaluate(NumericSnapshotInput const& in) noexcept;
};
}
