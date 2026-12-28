#pragma once
#include "signed_boot_attestation.hpp"
#if defined(ESP_PLATFORM)
#include "nvs.h"
#elif defined(THERMION_TEST_NVS)
#include "../nvs_test_api.hpp"
#endif
namespace thm::qualification {
// Exact existing signed wire representation, with no native padding.
using InstalledManifestBytes=std::array<std::uint8_t,186>;
[[nodiscard]] constexpr std::optional<InstalledManifest> decode_installed_manifest(
    InstalledManifestBytes const& bytes,candidate::BootSlot slot) noexcept {
    using namespace candidate;
    constexpr auto domain=encode_manifest({}); 
    for(std::size_t i=0;i<16;++i)if(bytes[i]!=domain[i])return {};
    std::size_t pos=16;
    auto read64=[&]() constexpr noexcept {
        std::uint64_t value{};
        for(unsigned i=0;i<8;++i)value=(value<<8)|bytes[pos++];
        return value;
    };
    auto copy=[&](auto& dest) constexpr noexcept {for(auto& b:dest)b=bytes[pos++];};
    InstalledManifest result{};
    auto& m=result.manifest;
    m.product=read64();m.security_version=read64();copy(m.image.digest);
    m.image.bytes=read64();m.image.target=static_cast<BootSlot>(bytes[pos++]);m.image.layout=read64();
    m.rollback.generation=read64();m.rollback.slot=static_cast<BootSlot>(bytes[pos++]);copy(m.rollback.digest);
    copy(result.signature);
    if(!known_slot(slot)||!known_slot(m.image.target)||m.image.target!=slot||
       !known_slot(m.rollback.slot)||m.rollback.slot==slot||!m.product||!m.security_version||
       !m.image.bytes||!m.image.layout||!m.rollback.generation||!known_digest(m.image.digest)||
       !known_digest(m.rollback.digest)||m.image.digest==m.rollback.digest)return {};
    // Defensive canonical round-trip; only the original V1 wire is accepted.
    const auto canonical=encode_manifest(m);
    for(std::size_t i=0;i<canonical.size();++i)if(canonical[i]!=bytes[i])return {};
    return result;
}
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
// Read-only existing namespace; never initializes, creates, repairs or
// writes NVS. Stored manifest remains untrusted until signature and
// running-partition readback are validated. Serialized exclusive owner.
class NvsInstalledManifest final {
    nvs_handle_t handle_{};
    bool attempted_{},busy_{};
    [[nodiscard]] std::optional<InstalledManifest> read(candidate::BootSlot) noexcept;
public:
    NvsInstalledManifest() noexcept=default;
    ~NvsInstalledManifest();
    NvsInstalledManifest(NvsInstalledManifest const&)=delete;
    NvsInstalledManifest& operator=(NvsInstalledManifest const&)=delete;
    [[nodiscard]] bool open_existing(bool local_approval) noexcept;
    [[nodiscard]] InstalledManifestSource source() & noexcept;
    InstalledManifestSource source() &&=delete;
    void close() noexcept;
};
#endif
}
