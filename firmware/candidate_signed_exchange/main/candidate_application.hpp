#pragma once
#include "durable_local_service.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/mock_safety.hpp"
#include "thm/api_mode_status_owner.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// First common non-actuating application root. No sensor input or hardware
// provider admitted here; unknown evidence must keep all modes inhibited.
// Configuration is explicitly supplied synthetic contract data, not
// a board profile or calibrated temperature limit. One serialized caller.
class CandidateApplication final {
    thm::MockSensor sensor_;
    thm::MockSafety safety_;
    thm::MockModes modes_;
    candidate::ApiModeStatusOwner status_;
    DurableLocalService service_;
    std::uint64_t config_;
    thm::MockSafetyDecision decision_{};
    bool busy_{},closed_{};
    [[nodiscard]] bool refresh() noexcept;
    void stop_raw() noexcept;
public:
    CandidateApplication(thm::MockSafetyConfig config,candidate::NetworkTick status_age) noexcept:
        sensor_(config.sensor),safety_(config),modes_(config.generation),
        status_(modes_,status_age),config_(config.generation){}
    ~CandidateApplication();
    CandidateApplication(CandidateApplication const&)=delete;
    CandidateApplication& operator=(CandidateApplication const&)=delete;
    [[nodiscard]] bool open_existing(std::string_view,std::string_view,candidate::AuthKey,
        candidate::AuthKey,CheckpointAnchorPort) noexcept;
    [[nodiscard]] std::optional<std::uint64_t> generation() noexcept;
    [[nodiscard]] bool install_package(std::span<std::uint8_t const>,std::uint64_t,bool) noexcept;
    [[nodiscard]] bool revoke(std::uint64_t,bool) noexcept;
    [[nodiscard]] bool start(candidate::NetworkStatusPort,candidate::NetworkTick ttl,
        candidate::NetworkTick expiry,candidate::AuthKey client_seed,candidate::AuthKey server_seed,
        EntropyAuthorityPort={}) noexcept;
    [[nodiscard]] bool begin_for(candidate::ApiOperation,std::uint64_t mode_generation,
        candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] ChallengeTcpResult step() noexcept;
    [[nodiscard]] bool poll_idle() noexcept;
    [[nodiscard]] thm::ModeView mode() const noexcept{return modes_.view();}
    [[nodiscard]] thm::MockSafetyDecision safety() const noexcept{return decision_;}
    [[nodiscard]] bool running() const noexcept{return !busy_&&!closed_&&service_.running();}
    [[nodiscard]] bool active() const noexcept{return !busy_&&!closed_&&service_.active();}
    void stop() noexcept;
    void close() noexcept;
};
}
#endif
