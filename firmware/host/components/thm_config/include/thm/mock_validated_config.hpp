#pragma once
#include "thm/mock_config.hpp"
#include "thm/validated_config_contracts.hpp"
namespace thm {
// Borrowed serialized owner. Copies only, no storage handle or reload.
[[nodiscard]] inline MockValidatedConfigPort validated_config_port(MockConfig const& owner) noexcept {
    return {&owner,[](void const* p) noexcept {
        return static_cast<MockConfig const*>(p)->view();
    }};
}
MockValidatedConfigPort validated_config_port(MockConfig const&&)=delete;
}
