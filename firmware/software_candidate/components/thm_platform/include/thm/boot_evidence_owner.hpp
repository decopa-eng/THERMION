#pragma once
#include "thm/boot_evidence.hpp"
namespace thm::candidate {
// Native platform boundary. Without an admitted backend, returns unavailable.
// Caller-provided fixture evidence is not physical boot or security proof.
struct BootEvidenceSource {
    void* context{};
    std::optional<BootEvidence> (*read)(void*) noexcept{};
};
class BootEvidenceOwner final {
    BootEvidenceSource source_;
    std::optional<Tick> last_now_{};
    std::optional<BootEvidence> prior_{};
    bool terminal_{};
public:
    explicit BootEvidenceOwner(BootEvidenceSource source={}) noexcept:source_(source){}
    BootEvidenceOwner(BootEvidenceOwner const&)=delete;
    BootEvidenceOwner& operator=(BootEvidenceOwner const&)=delete;
    [[nodiscard]] std::optional<BootEvidence> current(std::optional<Tick>) noexcept;
    [[nodiscard]] BootEvidencePort port() & noexcept;
    BootEvidencePort port() &&=delete;
};
}
