#pragma once
#include "thm/api_credentials.hpp"
#include "thm/native_api_contract.hpp"
#include <span>
namespace thm::qualification {
// Public-only signed configuration. Scope is a separately provisioned,
// deployment-specific identifier. No private key, storage or enrollment UI.
struct PeerProvision {
    candidate::ApiCredential credential{};
    candidate::AuthKey server_pin{};
    constexpr bool operator==(PeerProvision const&) const noexcept=default;
};
using ProvisionBytes=std::array<std::uint8_t,187>;
// Detached Ed25519 signature appended to the existing canonical transcript.
// No new signing domain, private material, transport or storage authority.
using ProvisionPackageBytes=std::array<std::uint8_t,ProvisionBytes{}.size()+candidate::AuthSignature{}.size()>;
[[nodiscard]] ProvisionBytes encode_peer_provision(candidate::AuthKey const& scope,PeerProvision const&) noexcept;
// Public replay checkpoint. Provider must supply a trusted, atomic,
// rollback-resistant compare-and-replace operation. Never restore authority
// from a checkpoint. The default constructor below is volatile only.
struct ProvisionCheckpoint {
    candidate::AuthKey root{},scope{};
    std::uint64_t generation{};
    candidate::AuthEpoch last_epoch{};
    constexpr bool operator==(ProvisionCheckpoint const&) const noexcept=default;
};
// Canonical public checkpoint: 112 data bytes and SHA-256 corruption
// checksum. The checksum is not authentication or rollback resistance.
using CheckpointBytes=std::array<std::uint8_t,144>;
// Typed validation is independent of serialization and checksum verification.
[[nodiscard]] bool valid_checkpoint(ProvisionCheckpoint const&) noexcept;
[[nodiscard]] CheckpointBytes encode_checkpoint(ProvisionCheckpoint const&) noexcept;
// SHA-256 of the same 112 canonical payload bytes, without the full wire record.
[[nodiscard]] candidate::AuthKey checkpoint_digest(ProvisionCheckpoint const&) noexcept;
[[nodiscard]] std::optional<ProvisionCheckpoint> decode_checkpoint(std::span<std::uint8_t const>) noexcept;
struct ProvisionCheckpointPort {
    void* context{};
    std::optional<ProvisionCheckpoint> (*load)(void*) noexcept{};
    bool (*replace)(void*,ProvisionCheckpoint const&,ProvisionCheckpoint const&) noexcept{};
};
class PeerProvisionOwner;
// Immutable local issuance record, not a wire credential or signature.
// The issuing owner must outlive all copies. Only that live owner's
// current signed generation and epoch can admit it into the bound path.
class IssuedLocalRequest final {
    friend class PeerProvisionOwner;
    friend class LocalClientExchange;
    friend class ChallengeListener;
    PeerProvisionOwner const* owner_;
    std::uint64_t generation_;
    candidate::AuthEpoch epoch_;
    candidate::ApiRequest request_;
    IssuedLocalRequest(PeerProvisionOwner const* owner,std::uint64_t generation,
        candidate::AuthEpoch const& epoch,candidate::ApiRequest request) noexcept:
        owner_(owner),generation_(generation),epoch_(epoch),request_(request){}
public:
    [[nodiscard]] candidate::SessionToken token() const noexcept{return request_.token;}
};
// Serialized trust boundary. Root and scope are out-of-band inputs.
// The journal-backed overload requires an existing trusted checkpoint,
// including explicit generation-zero initialization by a separate authority.
class PeerProvisionOwner final {
    friend class ChallengeClient;
    friend class SignedReplyServer;
    friend class ChallengeListener;
    friend class LocalClientExchange;
    friend class NvsProvisionAuthority;
    // Single copy of immutable root/scope, retained across transitions.
    ProvisionCheckpoint checkpoint_{};
    // Keep the 64-bit counter next to the aligned checkpoint, before
    // the pointer-width journal. Avoid extra padding on ESP32-C3.
    std::uint64_t issued_operation_{},client_operation_{},server_operation_{};
    ProvisionCheckpointPort journal_{};
    bool journaled_{},busy_{};
    std::optional<PeerProvision> active_{};
    std::optional<candidate::NetworkTick> last_{};
    bool retired_{};
    [[nodiscard]] bool observe(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool advance(ProvisionCheckpoint const&) noexcept;
    [[nodiscard]] bool consistent() noexcept;
    void retire() noexcept;
    [[nodiscard]] bool matches_issued(IssuedLocalRequest const&) const noexcept;
    // Serialized peers call only after their final live checked credential
    // read, with no intervening provider callback. Not a network grant.
    [[nodiscard]] bool operation_available(candidate::ApiCredential const&,std::uint64_t,bool client) const noexcept;
    [[nodiscard]] bool consume_operation(candidate::ApiCredential const&,std::uint64_t,bool client) noexcept;
    // A listener may dispatch only its own already consumed accept grant,
    // and only until a newer shared server operation supersedes it.
    [[nodiscard]] bool accepted_operation_current(candidate::ApiCredential const&,std::uint64_t) const noexcept;
    [[nodiscard]] bool signed_operation_current(candidate::ApiCredential const&,std::uint64_t) const noexcept;
    // Passive construction snapshots only, not live authority. The peers
    // independently use checked_port() and confirm the complete bound pair
    // after construction-time provider callbacks.
    [[nodiscard]] candidate::AuthKey pin_snapshot() const noexcept {
        return !busy_&&!retired_&&active_?active_->server_pin:candidate::AuthKey{};
    }
    [[nodiscard]] bool matches_pair(candidate::ApiCredential const& credential,
        candidate::AuthKey const& pin) const noexcept {
        return !busy_&&!retired_&&active_&&active_->credential==credential&&active_->server_pin==pin;
    }
public:
    PeerProvisionOwner(candidate::AuthKey root,candidate::AuthKey scope) noexcept;
    PeerProvisionOwner(candidate::AuthKey root,candidate::AuthKey scope,ProvisionCheckpointPort) noexcept;
    PeerProvisionOwner(PeerProvisionOwner const&)=delete;
    PeerProvisionOwner& operator=(PeerProvisionOwner const&)=delete;
    [[nodiscard]] bool install(PeerProvision,candidate::AuthSignature,std::uint64_t expected,
        std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    // Exact transcript || signature from an external provisioning process.
    // Parse and snapshot before callbacks; same install authority and
    // durable generation checks as the typed entry. No automatic approval.
    [[nodiscard]] bool install_package(std::span<std::uint8_t const>,std::uint64_t expected,
        std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    [[nodiscard]] bool revoke(std::uint64_t expected,std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    [[nodiscard]] bool tick(std::optional<candidate::NetworkTick>) noexcept;
    // Trusted local caller, not a network API. Assign only from the live
    // signed credential, in its server clock domain. The operation number
    // is consumed at issuance, strictly above every role's watermark;
    // never retry or infer authority from a token.
    // Unique within this owner/generation, not a durable operation ledger.
    // Raw qualification helper: use issue_bound_request for immutable provenance.
    [[nodiscard]] std::optional<candidate::ApiRequest> issue_local_request(
        candidate::ApiOperation,std::uint64_t mode_generation,candidate::NetworkTick expiry,
        std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    [[nodiscard]] std::optional<IssuedLocalRequest> issue_bound_request(
        candidate::ApiOperation,std::uint64_t mode_generation,candidate::NetworkTick expiry,
        std::optional<candidate::NetworkTick> now,bool local_approval) noexcept;
    [[nodiscard]] std::optional<PeerProvision> current() const noexcept{return busy_?std::nullopt:active_;}
    [[nodiscard]] candidate::CredentialPort port() const & noexcept;
    candidate::CredentialPort port() const &&=delete;
    // Live checked read for bound peers; no cross-domain clock comparison.
    [[nodiscard]] candidate::CredentialPort checked_port() & noexcept;
    // Server-domain clock and durable consistency in one guarded read.
    [[nodiscard]] std::optional<candidate::ApiCredential> checked_at(std::optional<candidate::NetworkTick>) noexcept;
    candidate::CredentialPort checked_port() &&=delete;
};
}
