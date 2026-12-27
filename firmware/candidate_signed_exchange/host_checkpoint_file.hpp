#pragma once
#include "peer_provision.hpp"
namespace thm::qualification {
// Native qualification only. Atomic file replacement and corruption checking
// are NOT rollback-resistant storage. Never admit this as a production trust
// provider without an independently enforced monotonic anchor.
class HostCheckpointFile final {
    int dir_{-1};
    [[nodiscard]] std::optional<ProvisionCheckpoint> load_unlocked() noexcept;
    [[nodiscard]] bool write_unlocked(ProvisionCheckpoint const&,bool initial) noexcept;
    [[nodiscard]] bool replace(ProvisionCheckpoint const&,ProvisionCheckpoint const&) noexcept;
public:
    explicit HostCheckpointFile(int directory_fd) noexcept;
    ~HostCheckpointFile();
    HostCheckpointFile(HostCheckpointFile const&)=delete;
    HostCheckpointFile& operator=(HostCheckpointFile const&)=delete;
    [[nodiscard]] bool initialize(ProvisionCheckpoint const&) noexcept;
    [[nodiscard]] std::optional<ProvisionCheckpoint> load() noexcept;
    [[nodiscard]] ProvisionCheckpointPort test_port() & noexcept;
    ProvisionCheckpointPort test_port() &&=delete;
};
}
