#pragma once
#include "thm/local_ui_contracts.hpp"
namespace thm {
class MockLocalUi final {
    std::uint64_t session_;
    std::uint64_t last_sequence_{};
    LocalIntentPort intent_;
    LocalStopPort stop_;
    bool lost_{};
public:
    explicit MockLocalUi(std::uint64_t session,LocalIntentPort intent,LocalStopPort stop) noexcept
        :session_(session),intent_(intent),stop_(stop),lost_(session==0){}
    MockLocalUi(MockLocalUi const&)=delete;
    MockLocalUi& operator=(MockLocalUi const&)=delete;
    [[nodiscard]] LocalStopStatus stop() noexcept;
    // Trusted fixture loss notification independent of event metadata.
    [[nodiscard]] LocalInputResult notify_loss() noexcept;
    [[nodiscard]] LocalInputResult input(LocalInputEvent const& event) noexcept;
    [[nodiscard]] static LocalDisplay project(DiagnosticSnapshot const& snapshot) noexcept;
};
}
