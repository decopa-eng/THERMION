#pragma once
#ifdef ESP_PLATFORM
#include "leased_ota_stager.hpp"
#include "sdk_boot_observation.hpp"
#include "nvs_installed_manifest.hpp"
#include "esp_ota_ops.h"
namespace thm::qualification {
// No raw backend port escapes. Keep object in boot-lifetime storage on
// unknown cleanup; destructor never retries a write or erases a slot.
class SdkOtaStager final {
    const OtaLayoutPolicy layout_;
    const OtaStageAuthority authority_;
    esp_partition_t const* target_{};
    std::optional<candidate::UpdateRequest> request_{};
    std::optional<esp_ota_handle_t> handle_{};
    NvsManifestWriter manifest_writer_;
    LeasedOtaStager stager_;
    [[nodiscard]] bool begin(candidate::UpdateRequest const&) noexcept;
    [[nodiscard]] bool current_target() const noexcept;
    [[nodiscard]] bool write(std::span<std::uint8_t const>) noexcept;
    [[nodiscard]] bool finish() noexcept;
    [[nodiscard]] bool read(std::size_t,std::span<std::uint8_t>) noexcept;
    [[nodiscard]] bool abort() noexcept;
public:
    SdkOtaStager(candidate::ConfiguredUpdateOwner&,candidate::ImageTrustPolicy,OtaLayoutPolicy,OtaStageAuthority) noexcept;
    SdkOtaStager(SdkOtaStager const&)=delete;
    SdkOtaStager& operator=(SdkOtaStager const&)=delete;
    [[nodiscard]] OtaStageResult stage(candidate::UpdateRequest const&,candidate::SignedImageView,bool) noexcept;
};
}
#endif
