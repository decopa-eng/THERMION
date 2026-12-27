#pragma once
#include "thm/flash_lease.hpp"
namespace thm::candidate {
enum class CompletionDisposition : std::uint8_t { held_release, drained_release };
struct LeaseCompletionEvidence {
    FlashTicket ticket{};
    Tick observed_at{};
    CompletionDisposition disposition{};
};
struct LeaseCompletionEvidencePort {
    void const* context{};
    std::optional<LeaseCompletionEvidence> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<LeaseCompletionEvidence> current() const noexcept {
        return context&&read?read(context):std::nullopt;
    }
};
}
