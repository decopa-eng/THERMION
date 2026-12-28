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
[[nodiscard]] constexpr InstalledManifestBytes encode_installed_manifest(InstalledManifest const& value) noexcept {
    InstalledManifestBytes bytes{};
    const auto manifest=candidate::encode_manifest(value.manifest);
    std::size_t pos{};
    for(auto b:manifest)bytes[pos++]=b;
    for(auto b:value.signature)bytes[pos++]=b;
    return bytes;
}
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
// Serialized one-shot manifest writer for a leased staging transaction.
// Caller must hold the exact independently admitted flash lease and have
// verified the candidate's complete readback. This is not a selection port.
// Existing namespace and matching signed running manifest required.
// No restoration or retry after an uncertain write.
enum class ManifestCommit : std::uint8_t { refused, committed, unknown };
class NvsManifestWriter final {
    const candidate::ImageTrustPolicy policy_;
    bool attempted_{},busy_{};
public:
    explicit NvsManifestWriter(candidate::ImageTrustPolicy policy) noexcept:policy_(policy){}
    NvsManifestWriter(NvsManifestWriter const&)=delete;
    NvsManifestWriter& operator=(NvsManifestWriter const&)=delete;
    [[nodiscard]] ManifestCommit commit(candidate::UpdateRequest const&,InstalledManifest const&) noexcept;
};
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
