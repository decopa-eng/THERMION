#include "thm/mock_unavailable_storage.hpp"
namespace thm {
ConfigRead MockUnavailableStorage::read_config(void*) noexcept {return {ConfigReadStatus::unavailable,{}};}
FaultRead MockUnavailableStorage::read_fault(void*) noexcept {return {ConfigReadStatus::unavailable,{}};}
ConfigCommit MockUnavailableStorage::commit_config(void*,MockConfigRecord const&,MockConfigRecord const&) noexcept {return ConfigCommit::not_committed;}
ConfigCommit MockUnavailableStorage::commit_fault(void*,FaultRecord const&,FaultRecord const&) noexcept {return ConfigCommit::not_committed;}
ConfigStoragePort MockUnavailableStorage::config() & noexcept {return {this,read_config,commit_config};}
FaultStoragePort MockUnavailableStorage::faults() & noexcept {return {this,read_fault,commit_fault};}
}
