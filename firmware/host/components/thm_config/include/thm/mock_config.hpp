#pragma once
#include "thm/config_contracts.hpp"
namespace thm {
// Serialized instance-local preference owner. Views are copies; no mutable
// handle. Port must outlive owner. No automatic boot provisioning or erase.
class MockConfig final {
    ConfigStoragePort storage_;
    std::optional<MockConfigRecord> current_{};
    std::optional<MockConfigRecord> watermark_{};
    [[nodiscard]] ConfigOutcome outcome(ConfigStatus status,bool accepted=false,
                                         bool requested=false) const noexcept;
public:
    explicit MockConfig(ConfigStoragePort p) noexcept:storage_(p){}
    MockConfig(MockConfig const&)=delete;
    MockConfig& operator=(MockConfig const&)=delete;
    [[nodiscard]] std::optional<MockConfigRecord> view() const noexcept {return current_;}
    [[nodiscard]] ConfigOutcome reload() noexcept;
    [[nodiscard]] ConfigOutcome update(ConfigUpdate const& request) noexcept;
};
}
