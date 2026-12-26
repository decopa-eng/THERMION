#pragma once
#include "thm/output_status_contracts.hpp"
namespace thm {
// Passive historical observation; unavailable and malformed remain unknown.
class MockOutputStatusReader final {
    MockOutputStatusPort port_;
public:
    explicit MockOutputStatusReader(MockOutputStatusPort p) noexcept:port_(p){}
    [[nodiscard]] std::optional<MockOutputHistory> observe() const noexcept {
        return read_mock_output_history(port_);
    }
};
}
