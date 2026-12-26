#pragma once
#include "thm/mock_config.hpp"
#include "thm/gate_config_contracts.hpp"
namespace thm {
// Serialized borrowed provider; owner outlives the port. No storage callback.
[[nodiscard]] inline MockGateConfigPort gate_config_port(MockConfig const& owner) noexcept {
    return {&owner,[](void const* p) noexcept -> std::optional<MockConfigRecord> {
        return static_cast<MockConfig const*>(p)->view();
    }};
}
MockGateConfigPort gate_config_port(MockConfig const&&)=delete;
}
