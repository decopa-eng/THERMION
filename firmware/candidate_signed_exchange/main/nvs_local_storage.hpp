#pragma once
#include "thm/fault_record_contracts.hpp"
#if defined(ESP_PLATFORM)
#include "nvs.h"
#elif defined(THERMION_TEST_NVS)
#include "../nvs_test_api.hpp"
#endif
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// Existing, exclusive, initialized thm_local/records namespace only.
// Non-authoritative preferences and historical reasons, never peer trust,
// thermal calibration or boot evidence. No create, erase or automatic repair.
// Ports borrow this object; one serialized owner, destroy borrowers first.
class NvsLocalStorage final {
    const std::uint64_t domain_;
    nvs_handle_t handle_{};
    bool attempted_{},busy_{};
    void close_raw() noexcept;
    [[nodiscard]] ConfigRead read_config_raw(nvs_handle_t) const noexcept;
    [[nodiscard]] FaultRead read_fault_raw(nvs_handle_t) const noexcept;
    [[nodiscard]] ConfigRead read_config() noexcept;
    [[nodiscard]] FaultRead read_fault() noexcept;
    [[nodiscard]] ConfigCommit replace_config(MockConfigRecord const&,MockConfigRecord const&) noexcept;
    [[nodiscard]] ConfigCommit replace_fault(FaultRecord const&,FaultRecord const&) noexcept;
public:
    explicit NvsLocalStorage(std::uint64_t domain) noexcept:domain_(domain){}
    ~NvsLocalStorage();
    NvsLocalStorage(NvsLocalStorage const&)=delete;
    NvsLocalStorage& operator=(NvsLocalStorage const&)=delete;
    [[nodiscard]] bool open_existing(bool local_approval) noexcept;
    [[nodiscard]] ConfigStoragePort preferences() & noexcept;
    ConfigStoragePort preferences() &&=delete;
    [[nodiscard]] FaultStoragePort faults() & noexcept;
    FaultStoragePort faults() &&=delete;
    void close() noexcept;
};
}
#endif
