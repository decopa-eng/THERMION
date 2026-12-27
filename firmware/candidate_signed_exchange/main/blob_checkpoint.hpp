#pragma once
#include "peer_provision.hpp"
#ifdef ESP_PLATFORM
#include "nvs.h"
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
#ifdef ESP_PLATFORM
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
#endif
}
