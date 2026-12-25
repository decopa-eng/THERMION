#pragma once
#include "thm/fault_record_contracts.hpp"
namespace thm {
// No partition, NVS handle, flash operation, default, or durable state.
class MockUnavailableStorage final {
    static ConfigRead read_config(void*) noexcept;
    static FaultRead read_fault(void*) noexcept;
    static ConfigCommit commit_config(void*,MockConfigRecord const&,MockConfigRecord const&) noexcept;
    static ConfigCommit commit_fault(void*,FaultRecord const&,FaultRecord const&) noexcept;
public:
    MockUnavailableStorage()=default;
    MockUnavailableStorage(MockUnavailableStorage const&)=delete;
    MockUnavailableStorage& operator=(MockUnavailableStorage const&)=delete;
    [[nodiscard]] ConfigStoragePort config() & noexcept;
    [[nodiscard]] FaultStoragePort faults() & noexcept;
};
}
