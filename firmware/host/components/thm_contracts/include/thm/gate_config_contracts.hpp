#pragma once
#include "thm/config_contracts.hpp"
namespace thm {
// Last confirmed synthetic preference generation, not durable storage proof,
// a lease, or authorization to apply output.
struct MockGateConfigPort {
    void const* context{};
    std::optional<MockConfigRecord> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<MockConfigRecord> current() const noexcept {
        return context&&read?read(context):std::nullopt;
    }
};
}
