#pragma once
#include "peer_provision.hpp"
#ifdef ESP_PLATFORM
#include "nvs.h"
#elif defined(THERMION_TEST_NVS)
#include "../nvs_test_api.hpp"
#endif
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <string_view>
#endif
namespace thm::qualification {
// Serialized qualification backend. read must return the actual byte count;
// stage/commit must report success separately. Never initializes a missing
// record, erases storage or claims rollback-resistant authority.
struct CheckpointBlobPort {
    void* context{};
    bool (*read)(void*,CheckpointBytes&,std::size_t&) noexcept{};
    bool (*stage)(void*,CheckpointBytes const&) noexcept{};
    bool (*commit)(void*) noexcept{};
};
class BlobCheckpoint final {
    CheckpointBlobPort backend_;
    bool busy_{},retired_{};
    [[nodiscard]] std::optional<ProvisionCheckpoint> load_raw() noexcept;
    [[nodiscard]] std::optional<ProvisionCheckpoint> load() noexcept;
    [[nodiscard]] bool replace(ProvisionCheckpoint,ProvisionCheckpoint) noexcept;
public:
    explicit BlobCheckpoint(CheckpointBlobPort backend) noexcept:backend_(backend){}
    BlobCheckpoint(BlobCheckpoint const&)=delete;
    BlobCheckpoint& operator=(BlobCheckpoint const&)=delete;
    [[nodiscard]] ProvisionCheckpointPort test_port() & noexcept;
    ProvisionCheckpointPort test_port() &&=delete;
};
// Independent trusted anchor, provisioned for exactly one deployment.
// It must atomically persist the complete generation+digest pair, enforce
// monotonic advancement, and resist rollback independently of blob storage.
struct CheckpointAnchor {
    std::uint64_t generation{};
    candidate::AuthKey digest{};
    constexpr bool operator==(CheckpointAnchor const&) const noexcept=default;
};
[[nodiscard]] CheckpointAnchor checkpoint_anchor(ProvisionCheckpoint const&) noexcept;
struct CheckpointAnchorPort {
    void* context{};
    std::optional<CheckpointAnchor> (*load)(void*) noexcept{};
    bool (*advance)(void*,CheckpointAnchor const&,CheckpointAnchor const&) noexcept{};
};
// No automatic recovery: an interrupted two-provider commit may strand the
// next generation but cannot publish authority. Requires trusted, serialized
// independent providers; a second ordinary flash key is not such an anchor.
class AnchoredCheckpoint final {
    ProvisionCheckpointPort data_;
    CheckpointAnchorPort anchor_;
    bool busy_{},retired_{};
    [[nodiscard]] bool providers_valid() const noexcept;
    [[nodiscard]] bool matches(ProvisionCheckpoint const&,CheckpointAnchor const&) noexcept;
    [[nodiscard]] std::optional<ProvisionCheckpoint> load_raw() noexcept;
    [[nodiscard]] std::optional<ProvisionCheckpoint> load() noexcept;
    [[nodiscard]] bool replace(ProvisionCheckpoint,ProvisionCheckpoint) noexcept;
public:
    AnchoredCheckpoint(ProvisionCheckpointPort data,CheckpointAnchorPort anchor) noexcept:data_(data),anchor_(anchor){}
    AnchoredCheckpoint(AnchoredCheckpoint const&)=delete;
    AnchoredCheckpoint& operator=(AnchoredCheckpoint const&)=delete;
    [[nodiscard]] ProvisionCheckpointPort port() & noexcept;
    ProvisionCheckpointPort port() &&=delete;
};
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
// Caller owns an already-open dedicated NVS handle, and its lifetime.
// No implicit partition initialization, erase, namespace creation, or close.
// This is a link qualification adapter, not a production trust provider.
class NvsCheckpoint final {
    nvs_handle_t handle_;
    BlobCheckpoint blob_;
public:
    explicit NvsCheckpoint(nvs_handle_t handle) noexcept;
    NvsCheckpoint(NvsCheckpoint const&)=delete;
    NvsCheckpoint& operator=(NvsCheckpoint const&)=delete;
    [[nodiscard]] ProvisionCheckpointPort test_port() & noexcept{return blob_.test_port();}
    ProvisionCheckpointPort test_port() &&=delete;
};
// One-shot SDK journal owner. Caller supplies an existing initialized,
// exclusively owned NVS partition/namespace and independent trusted anchor.
// No initialization, repair, erase, default-partition fallback or implicit
// creation. Read-only admission precedes read/write open; the caller must
// prevent concurrent namespace/partition mutation throughout this lifetime.
// Anchor and this owner must outlive all borrowed provisioning ports.
class NvsProvisionJournal final {
    nvs_handle_t handle_{};
    std::optional<NvsCheckpoint> data_{};
    std::optional<AnchoredCheckpoint> joint_{};
    bool attempted_{},busy_{};
    void close_raw() noexcept;
    [[nodiscard]] std::optional<ProvisionCheckpoint> load() noexcept;
    [[nodiscard]] bool replace(ProvisionCheckpoint,ProvisionCheckpoint) noexcept;
public:
    NvsProvisionJournal() noexcept=default;
    ~NvsProvisionJournal();
    NvsProvisionJournal(NvsProvisionJournal const&)=delete;
    NvsProvisionJournal& operator=(NvsProvisionJournal const&)=delete;
    [[nodiscard]] bool open_existing(std::string_view partition,std::string_view name_space,
        candidate::AuthKey root,candidate::AuthKey scope,CheckpointAnchorPort) noexcept;
    [[nodiscard]] ProvisionCheckpointPort port() & noexcept;
    ProvisionCheckpointPort port() &&=delete;
    void close() noexcept;
};
// SDK composition: an authority can be borrowed only after the existing
// anchored journal has admitted it. No volatile fallback or restored
// active grant. All borrowed peers must be destroyed before this owner.
// Serialized owner task only; never close from a provider callback.
class NvsProvisionAuthority final {
    NvsProvisionJournal journal_;
    std::optional<PeerProvisionOwner> owner_{};
    bool attempted_{},closed_{},busy_{};
public:
    NvsProvisionAuthority() noexcept=default;
    ~NvsProvisionAuthority();
    NvsProvisionAuthority(NvsProvisionAuthority const&)=delete;
    NvsProvisionAuthority& operator=(NvsProvisionAuthority const&)=delete;
    [[nodiscard]] bool open_existing(std::string_view partition,std::string_view name_space,
        candidate::AuthKey root,candidate::AuthKey scope,CheckpointAnchorPort,
        std::optional<candidate::NetworkTick> now) noexcept;
    [[nodiscard]] PeerProvisionOwner* authority() & noexcept;
    PeerProvisionOwner* authority() &&=delete;
    // Live durable generation, not a grant or install reservation.
    // Initialized zero is distinct from absence.
    [[nodiscard]] std::optional<std::uint64_t> checkpoint_generation(
        std::optional<candidate::NetworkTick> now) noexcept;
    // Local terminal retirement, not a persistent signed revocation.
    // A previously borrowed owner remains alive but permanently denies.
    void close() noexcept;
};
#endif
}
