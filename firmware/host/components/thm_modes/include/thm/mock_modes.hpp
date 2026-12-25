#pragma once
#include "thm/mode_contracts.hpp"
namespace thm {
// Single-threaded instance-local intent owner. No output or permission.
class MockModes final {
    std::uint64_t config_;
    ModeView state_{MockIntent::stopped,1,false,false,{}};
    std::optional<Tick> last_now_{};
    std::uint64_t last_sequence_{};
    void rotate() noexcept;
    void revoke() noexcept;
public:
    explicit MockModes(std::uint64_t config) noexcept;
    MockModes(MockModes const&)=delete;
    MockModes& operator=(MockModes const&)=delete;
    [[nodiscard]] ModeView view() const noexcept {return state_;}
    [[nodiscard]] ModeView observe(ModeEvidence const& evidence) noexcept;
    // Independent STOP, including when clock or context is unavailable.
    void stop() noexcept;
    [[nodiscard]] ModeResult submit(ModeRequest const& request,ModeEvidence const& evidence) noexcept;
};
}
