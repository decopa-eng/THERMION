#pragma once
#include <array>
#include <cstdint>

namespace thm::update_mock {
inline constexpr std::uint32_t contract_revision=1;
enum class ImageKind : std::uint8_t { unknown, application, full_image };
enum class Finding : std::uint8_t { unknown, verified, rejected };
// Opaque synthetic identities, never physical addresses or product IDs.
struct TargetIdentity {
    std::uint64_t board{},layout{},boot{},security{};
    constexpr bool operator==(TargetIdentity const&) const noexcept=default;
};
using Digest=std::array<std::uint8_t,32>;
struct ImageIdentity {
    ImageKind kind{};
    TargetIdentity target{};
    std::uint64_t size{};
    Digest digest{};
    constexpr bool operator==(ImageIdentity const&) const noexcept=default;
};
struct Request {
    std::uint64_t generation{};
    ImageIdentity image{};
    constexpr bool operator==(Request const&) const noexcept=default;
};
// Test-only observations. No verification or authentication is performed here.
struct Observation {
    Finding finding{};
    Request bound{};
};
struct Context {
    TargetIdentity target{};
    ImageKind expected_kind{};
    std::uint64_t capacity{};
    Finding target_evidence{};
};
enum class Assessment : std::uint8_t {
    invalid_request, unknown_context, incompatible_kind, incompatible_target,
    exceeds_capacity, integrity_unverified, integrity_mismatch,
    authorization_unverified, authorization_mismatch, fixture_compatible
};
// Even fixture_compatible does NOT admit a write, boot selection or update.
[[nodiscard]] Assessment assess(Request const&,Context const&,
                                Observation const& integrity,
                                Observation const& authorization) noexcept;
}
