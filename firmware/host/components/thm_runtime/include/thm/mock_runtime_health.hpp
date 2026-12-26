#pragma once
#include "thm/runtime.hpp"
#include "thm/runtime_health_contracts.hpp"
namespace thm {
// Borrowed read-only adapter; serialized access, runtime outlives the port.
// Existing Runtime records successful steps but has no lost-event counter.
[[nodiscard]] inline MockRuntimeHealthPort runtime_health_port(Runtime const& runtime) noexcept {
    return {&runtime,[](void const* p) noexcept -> std::optional<MockRuntimeHealth> {
        auto const& owner=*static_cast<Runtime const*>(p);
        return MockRuntimeHealth{owner.state(),owner.steps(),std::nullopt};
    }};
}
MockRuntimeHealthPort runtime_health_port(Runtime const&&)=delete;
}
