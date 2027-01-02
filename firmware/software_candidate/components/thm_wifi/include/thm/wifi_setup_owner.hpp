#pragma once
#include "thm/wifi_setup.hpp"
namespace thm::candidate {
// Optional monotonic resampling for asynchronous platform confirmation.
// The exact-tick synthetic lane retains its original logical clock.
struct WifiSetupConfirmClock {
    void* context{};
    std::optional<NetworkTick> (*read)(void*) noexcept{};
};
// Optional provider-owned terminal event-stream witness. Unlike a missing
// link observation, an explicit sticky loss consumes an in-flight trial.
struct WifiSetupLossWitness {
    void* context{};
    bool (*retired)(void*) noexcept{};
};
// Single serialized provisioning transaction. Unknown cleanup/commit locks
// this instance. Never claims real association, connectivity or secret storage.
class WifiSetupOwner final {
    WifiSetupBackend backend_;
    WifiSetupApproval approval_;
    NetworkStatusPort network_;
    WifiSetupLossWitness loss_;
    NetworkTick const ttl_,trial_age_;
    NetworkTick started_at_{};
    std::optional<NetworkTick> last_now_{};
    std::optional<WifiSetupRequest> active_{};
    std::optional<WifiProfileRecord> previous_{};
    std::optional<WifiProfileRecord> watermark_{};
    std::optional<NetworkIdentity> committed_identity_{};
    std::uint64_t sequence_{},prior_link_{};
    bool terminal_{};
    [[nodiscard]] WifiSetupResult abort() noexcept;
    [[nodiscard]] bool network_lost() const noexcept;
    [[nodiscard]] bool clock(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] bool approved(WifiSetupAction,WifiSetupRequest const&,NetworkTick) noexcept;
    [[nodiscard]] bool matches(WifiTrialEvidence const&,std::optional<NetworkStatus> const&,NetworkTick) const noexcept;
public:
    // Default retains exact-tick synthetic policy. Explicit nonzero age
    // permits original timestamped asynchronous evidence, never retiming.
    WifiSetupOwner(WifiSetupBackend b,WifiSetupApproval a,NetworkStatusPort n,NetworkTick ttl,
        NetworkTick maximum_trial_age=0,WifiSetupLossWitness loss={}) noexcept:
        backend_(b),approval_(a),network_(n),loss_(loss),ttl_(ttl),trial_age_(maximum_trial_age){}
    WifiSetupOwner(WifiSetupOwner const&)=delete;
    WifiSetupOwner& operator=(WifiSetupOwner const&)=delete;
    [[nodiscard]] WifiSetupResult start(WifiSetupRequest const&,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] WifiSetupResult confirm(std::uint64_t,std::optional<NetworkTick>,WifiSetupConfirmClock={}) noexcept;
    [[nodiscard]] WifiSetupResult cancel(std::uint64_t,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] WifiSetupResult poll(std::optional<NetworkTick>) noexcept;
    // Receipt of the exact committed trial, not a live connectivity lease.
    [[nodiscard]] std::optional<NetworkIdentity> committed_identity() const noexcept{return committed_identity_;}
    [[nodiscard]] WifiSetupPort port() & noexcept;
    WifiSetupPort port() &&=delete;
};
}
