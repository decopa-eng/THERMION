#pragma once
#include "thm/mode_contracts.hpp"
#include "thm/safety_contracts.hpp"
namespace thm {
// Explicit synthetic local request, not authentication or a durable clear.
struct MockFaultResetRequest {
    MockSource source{};
    bool authorized{};
    std::uint64_t incident{};
    std::uint64_t generation{};
    std::uint64_t config{};
    Tick expires_at{};
};
[[nodiscard]] constexpr bool valid_mock_fault_reset(MockFaultResetRequest const& r,
                                                     std::optional<Tick> now) noexcept {
    return r.source==MockSource::local&&r.authorized&&r.incident&&r.generation&&r.config&&
           now&&*now<r.expires_at;
}
struct MockFaultResetPort {
    void* context{};
    MockAcknowledge (*request)(void*,MockFaultResetRequest const&,Tick) noexcept{};
    [[nodiscard]] MockAcknowledge send(MockFaultResetRequest const& r,Tick evaluated_at) const noexcept {
        return context&&request?request(context,r,evaluated_at):MockAcknowledge::refused;
    }
};
// Trusted serialized synthetic input owner, not caller-supplied evidence.
struct MockFaultResetInputPort {
    void* context{};
    std::optional<MockSafetyInput> (*read)(void*,Tick) noexcept{};
    [[nodiscard]] std::optional<MockSafetyInput> current(Tick now) const noexcept {
        return context&&read?read(context,now):std::nullopt;
    }
};
}
