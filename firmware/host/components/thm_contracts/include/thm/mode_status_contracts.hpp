#pragma once
#include "thm/mode_contracts.hpp"
namespace thm {
// Read-only instance-local historical intent, not a measured mode or lease.
// A previous denied request is not retained by the mode owner.
struct MockModeStatus {
    MockIntent admitted_intent{MockIntent::stopped};
    std::uint64_t generation{};
    bool ready{};
    bool terminal{};
    bool stop_asserted{true};
    std::optional<Tick> intent_expiry{};
    std::optional<MockIntent> last_requested_intent{}; // unknown in actual provider
};
struct MockModeStatusPort {
    void const* context{};
    std::optional<ModeView> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<ModeView> current() const noexcept {
        return context&&read?read(context):std::nullopt;
    }
};
}
