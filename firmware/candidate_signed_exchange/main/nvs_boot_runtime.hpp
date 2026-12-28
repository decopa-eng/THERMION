#pragma once
#include "signed_boot_attestation.hpp"
#if defined(ESP_PLATFORM)
#include "nvs.h"
#elif defined(THERMION_TEST_NVS)
#include "../nvs_test_api.hpp"
#endif
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Existing-only, exclusive, boot-lifetime local epoch reservation.
// The expected predecessor and device domain must be supplied by a
// trusted owner, not inferred from this NVS record. NVS alone is NOT
// tamper-resistant antirollback. No security or health promotion.
class NvsBootRuntime final {
    const std::uint64_t domain_;
    const BootRuntimeWitness independent_;
    nvs_handle_t handle_{};
    std::optional<std::uint64_t> generation_{};
    bool attempted_{},busy_{};
    [[nodiscard]] std::optional<std::uint64_t> read_epoch(nvs_handle_t) const noexcept;
    [[nodiscard]] std::optional<candidate::BootEvidence> observe(
        BootPartitionObservation const&,candidate::CandidateImage const&) noexcept;
    void close_raw() noexcept;
public:
    NvsBootRuntime(std::uint64_t domain,BootRuntimeWitness independent={}) noexcept:
        domain_(domain),independent_(independent){}
    ~NvsBootRuntime();
    NvsBootRuntime(NvsBootRuntime const&)=delete;
    NvsBootRuntime& operator=(NvsBootRuntime const&)=delete;
    // One authorized increment per boot-lifetime object. An uncertain
    // write consumes the attempt; never retry or compensate automatically.
    [[nodiscard]] bool reserve(std::uint64_t expected_previous,bool local_approval) noexcept;
    [[nodiscard]] std::optional<std::uint64_t> generation() noexcept;
    [[nodiscard]] BootRuntimeWitness witness() & noexcept;
    BootRuntimeWitness witness() &&=delete;
    void close() noexcept;
};
}
#endif
