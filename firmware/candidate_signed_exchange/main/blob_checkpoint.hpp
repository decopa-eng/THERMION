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
