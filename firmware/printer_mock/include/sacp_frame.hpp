#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <optional>

namespace thm::printer_mock {
inline constexpr std::uint32_t sacp_frame_revision=1;
// Local inspection cap, NOT the protocol maximum or a device capability.
inline constexpr std::size_t sacp_length_cap=1024;
inline constexpr std::size_t sacp_frame_cap=sacp_length_cap+7;
enum class SacpFrameStatus : std::uint8_t {
    truncated, wrong_marker, header_crc, length_outside_policy,
    unsupported_version, unsupported_peer, size_mismatch, checksum,
    unsupported_attribute, decoded
};
enum class SacpAttribute : std::uint8_t { request, acknowledgement };
struct SacpHeader {
    std::uint8_t receiver{},sender{};
    SacpAttribute attribute{};
    std::uint16_t sequence{};
    std::uint8_t command_set{},command_id{};
    std::size_t payload_size{};
};
struct SacpFrame {
    SacpFrameStatus status{};
    std::optional<SacpHeader> header{};
};
struct SacpPrefix {
    SacpFrameStatus status{};
    std::size_t frame_bytes{};
};
// Exactly seven bytes; decoded means prefix only, not complete integrity.
[[nodiscard]] SacpPrefix inspect_sacp_prefix(std::span<std::uint8_t const>) noexcept;
// Exact single-frame inspection; no resynchronization, stream, request
// correlation or authentication. No borrowed payload view is returned.
// A decoded header does not authorize interpreting the payload.
[[nodiscard]] SacpFrame inspect_sacp(std::span<std::uint8_t const>) noexcept;
}
