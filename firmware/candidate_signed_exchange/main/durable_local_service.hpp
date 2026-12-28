#pragma once
#include "blob_checkpoint.hpp"
#include "challenge_listener.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Application composition boundary for the admitted durable local service.
// All external ports share the platform monotonic boot epoch. The caller
// owns their lifetime, NVS exclusivity and the independent trusted anchor.
// No mutable provision owner escapes; no network setup, physical output,
// automatic grant, automatic restart or volatile storage fallback.
class DurableLocalService final {
    NvsProvisionAuthority authority_;
    std::optional<PlatformIssuedRuntime> runtime_{};
    bool busy_{};
    void stop_raw() noexcept;
public:
    DurableLocalService() noexcept=default;
    ~DurableLocalService();
    DurableLocalService(DurableLocalService const&)=delete;
    DurableLocalService& operator=(DurableLocalService const&)=delete;
    [[nodiscard]] bool open_existing(std::string_view partition,std::string_view name_space,
        candidate::AuthKey root,candidate::AuthKey scope,CheckpointAnchorPort) noexcept;
    [[nodiscard]] std::optional<std::uint64_t> generation() noexcept;
    // Stop the runtime before replacing or durably revoking a grant.
    [[nodiscard]] bool install_package(std::span<std::uint8_t const>,std::uint64_t expected,bool local_approval) noexcept;
    [[nodiscard]] bool revoke(std::uint64_t expected,bool local_approval) noexcept;
    [[nodiscard]] bool start(candidate::NetworkStatusPort,candidate::ApiStatusPort,thm::MockModes&,
        candidate::NetworkTick ttl,candidate::NetworkTick expiry,candidate::AuthKey client_seed,
        candidate::AuthKey server_seed,EntropyAuthorityPort={}) noexcept;
    [[nodiscard]] bool begin_for(candidate::ApiOperation,std::uint64_t mode_generation,
        candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] ChallengeTcpResult step() noexcept;
    [[nodiscard]] bool poll_idle() noexcept;
    [[nodiscard]] bool running() const noexcept{return !busy_&&runtime_&&runtime_->running();}
    [[nodiscard]] bool active() const noexcept{return !busy_&&runtime_&&runtime_->active();}
    [[nodiscard]] std::optional<candidate::NetworkTick> cleanup_deadline() const noexcept {
        return !busy_&&runtime_?runtime_->cleanup_deadline():std::nullopt;
    }
    // Stop is local, reversible by explicit start with an admitted grant.
    // Close is terminal and never changes the durable generation itself.
    void stop() noexcept;
    void close() noexcept;
};
}
#endif
