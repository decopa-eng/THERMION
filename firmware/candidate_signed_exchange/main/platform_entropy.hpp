#pragma once
#include "challenge_client.hpp"
namespace thm::qualification {
// Serialized source authority: a nonzero generation denotes a caller-owned
// continuous entropy lease. The authority must guarantee the source stays
// enabled throughout each read, including sleep/ADC transitions.
// Neither network readiness nor a successful RNG call establishes this lease.
struct EntropyAuthorityPort {
    void const* context{};
    std::uint64_t (*generation)(void const*) noexcept{};
};
class PlatformEntropy final {
    EntropyAuthorityPort authority_;
    std::uint64_t bound_{};
    bool busy_{},retired_{};
    [[nodiscard]] bool fill(ChallengeEntropy&) noexcept;
    // Called only while busy_; zero denotes terminal authority failure.
    [[nodiscard]] std::uint64_t bind_lease() noexcept;
public:
    explicit PlatformEntropy(EntropyAuthorityPort authority={}) noexcept:authority_(authority){}
    PlatformEntropy(PlatformEntropy const&)=delete;
    PlatformEntropy& operator=(PlatformEntropy const&)=delete;
    // Configuration check only: does not assert a live physical lease.
    [[nodiscard]] bool configured() const noexcept {
#ifdef ESP_PLATFORM
        return authority_.context&&authority_.generation;
#else
        return bool(authority_.context)==bool(authority_.generation);
#endif
    }
    // Observe and bind authority without sampling or enabling the RNG.
    // A missing/replaced lease retires this adapter. This is an observation,
    // not proof of physical entropy quality or future lease continuity.
    [[nodiscard]] bool observe_lease() noexcept;
    // Output is all-zero on failure, including callback mutation of caller storage.
    [[nodiscard]] ChallengeEntropyPort port() noexcept;
};
}
