#pragma once
#include "update_lifecycle.hpp"
#include <span>

namespace thm::update_mock {
inline constexpr std::uint8_t checkpoint_revision=1;
inline constexpr std::size_t checkpoint_bytes=166;
using CheckpointBytes=std::array<std::uint8_t,checkpoint_bytes>;
// Historical fixture data, never a resume token or a grant of authority.
struct Checkpoint {
    Request request{};
    ImageIdentity prior{};
    Phase phase{};
    std::uint64_t sequence{};
    constexpr bool operator==(Checkpoint const&) const noexcept=default;
};
enum class RestartDisposition : std::uint8_t {
    unknown_record, fresh_reconciliation_required
};
[[nodiscard]] std::optional<CheckpointBytes> encode_checkpoint(Checkpoint const&) noexcept;
[[nodiscard]] std::optional<Checkpoint> decode_checkpoint(std::span<std::uint8_t const>) noexcept;
[[nodiscard]] RestartDisposition inspect_restart(std::span<std::uint8_t const>) noexcept;
}
