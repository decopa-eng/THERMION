#pragma once
#include "thm/network_mock_contracts.hpp"
#include <array>
#include <cstddef>
namespace thm {
inline constexpr std::uint32_t mqtt_mock_revision=1;
inline constexpr std::size_t mqtt_mock_capacity=32, mqtt_mock_slots=2;
enum class MqttPhase : std::uint8_t { idle, connecting, connected, peer_verified, ready, retiring, faulted };
enum class MqttResult : std::uint8_t { accepted, ignored, rejected, retired, unavailable, full };
enum class MqttStep : std::uint8_t { connected, peer_verified, ready };
struct MqttPolicy {
    Tick lifetime{};
    std::uint32_t maximum_sessions{}, maximum_messages{};
    std::uint32_t expected_peer{};
};
struct MqttSessionId {
    std::uint64_t link{}, generation{};
    constexpr bool operator==(MqttSessionId const&) const noexcept=default;
};
struct MqttMessageId {
    MqttSessionId session{};
    std::uint64_t sequence{};
    constexpr bool operator==(MqttMessageId const&) const noexcept=default;
};
struct MqttPayload {
    MqttMessageId id{};
    std::array<std::uint8_t,mqtt_mock_capacity> bytes{};
    std::size_t size{};
};
struct MqttView {
    MqttPhase phase{MqttPhase::idle};
    std::optional<MqttSessionId> session{};
    std::optional<Tick> deadline{};
    bool cleanup_required{};
    std::size_t outbound_owned{};
    bool outbound_inflight{}, transport_acknowledged{};
    bool inbound_partial{}, inbound_complete{};
    // Transport ACK and complete body are not application acceptance or authority.
};
}
