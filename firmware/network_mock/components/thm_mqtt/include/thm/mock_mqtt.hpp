#pragma once
#include "thm/mqtt_mock_contracts.hpp"
#include <span>
namespace thm {
// Serialized synthetic owner. Current link token must come from one live
// producer at every call. No SDK, actual MQTT IDs/QoS, socket or authentication.
class MockMqtt final {
    MqttPolicy policy_;
    MqttPhase phase_{MqttPhase::idle};
    std::optional<Tick> now_{},deadline_{};
    // Valid current identity is always the high-water identity.
    std::uint64_t highest_link_{};
    std::uint32_t sessions_{},messages_{};
    std::optional<MqttSessionId> owned_{};
    // All slots belong to owned_; retain only bounded per-message fields.
    // Public payloads reconstruct the full session identity after correlation.
    static_assert(mqtt_mock_capacity<=255U);
    struct Slot {
        std::uint32_t sequence{};
        std::array<std::uint8_t,mqtt_mock_capacity> bytes{};
        std::uint8_t size{};
    };
    std::array<Slot,mqtt_mock_slots> queue_{};
    std::size_t head_{},count_{};
    bool inflight_{},acked_{},terminal_{},link_valid_{};
    Slot incoming_{};
    std::size_t received_{};
    std::uint64_t inbound_high_{};
    bool assembling_{},complete_{};
    void clear_payloads() noexcept;
    void retire(bool terminal=false) noexcept;
    bool refresh(std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult correlate(MqttSessionId id,std::optional<std::uint64_t> link,Tick now,bool ready_only) noexcept;
public:
    explicit MockMqtt(MqttPolicy p) noexcept;
    MockMqtt(MockMqtt const&)=delete;
    MockMqtt& operator=(MockMqtt const&)=delete;
    [[nodiscard]] MqttResult begin(std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult step(MqttSessionId id,MqttStep step,std::uint32_t peer,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult enqueue(MqttSessionId id,std::span<std::uint8_t const> body,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] std::optional<MqttPayload> dispatch(MqttSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult acknowledge(MqttMessageId id,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] std::optional<MqttMessageId> take_delivery(MqttSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult inbound_begin(MqttMessageId id,std::size_t size,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult inbound_append(MqttMessageId id,std::size_t offset,std::span<std::uint8_t const> body,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttResult inbound_complete(MqttMessageId id,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] std::optional<MqttPayload> take_inbound(MqttSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
    [[nodiscard]] MqttView observe(std::optional<std::uint64_t> link,Tick now) noexcept;
    void cancel() noexcept;
    [[nodiscard]] MqttResult cleanup_complete(MqttSessionId id,std::optional<std::uint64_t> link,Tick now) noexcept;
};
}
