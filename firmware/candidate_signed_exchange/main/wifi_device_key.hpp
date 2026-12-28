#pragma once
#include "candidate_application.hpp"
#include "platform_clock.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <algorithm>
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#include "esp_efuse.h"
#include "esp_efuse_table.h"
#include "psa/crypto.h"
#include "psa_crypto_driver_esp_hmac_opaque.h"
#endif
namespace thm::qualification {
using WifiDeviceKey=std::array<std::uint8_t,32>;
using WifiKeyContext=std::array<std::uint8_t,32>;
// Stable device-domain wrapping key, distinct from other HMAC uses.
// Generation/profile belong to the release policy and AEAD header, not
// this KDF, so the writer can authenticate a prior generation.
[[nodiscard]] constexpr WifiKeyContext wifi_key_context(std::uint64_t domain) noexcept {
    WifiKeyContext value{'T','H','M','-','W','I','F','I','-','S','E','A','L','-','K','E','Y','-','V','1'};
    for(unsigned i=0;i<8;++i)value[24+i]=static_cast<std::uint8_t>(domain>>((7-i)*8));
    return value;
}
static_assert(wifi_key_context(0x8123456789abcdefULL)[24]==0x81&&
    wifi_key_context(0x8123456789abcdefULL)[31]==0xef);
struct WifiHardwareKeyPort {
    void* context{};
    bool (*protected_root)(void*) noexcept{};
    bool (*derive)(void*,WifiKeyContext const&,WifiDeviceKey&) noexcept{};
};
struct WifiKeyReleaseAuthority {
    void* context{};
    // Trusted local current selected profile and exclusive crypto owner.
    // The caller retains this authority for the complete synchronous use.
    bool (*check)(void*,std::uint64_t,candidate::WifiProfileRecord,candidate::NetworkTick) noexcept{};
};
class WifiDeviceKeyOwner final {
    const std::uint64_t domain_;
    const WifiHardwareKeyPort hardware_;
    const WifiKeyReleaseAuthority authority_;
    bool busy_{};
    [[nodiscard]] bool resolve(std::uint64_t domain,candidate::WifiProfileRecord profile,
        candidate::NetworkTick deadline,WifiDeviceKey& out) noexcept {
        sodium_memzero(out.data(),out.size());
        if(busy_||!domain_||domain!=domain_||!profile.generation||!profile.profile||
           !hardware_.context||!hardware_.protected_root||!hardware_.derive||
           !authority_.context||!authority_.check)return false;
        busy_=true;
        struct Guard{bool& busy;WifiDeviceKey& output;bool success{};
            ~Guard(){busy=false;if(!success)sodium_memzero(output.data(),output.size());}} guard{busy_,out};
        const auto start=platform_monotonic_tick();
        if(!start||*start>=deadline)return false;
        auto floor=*start;
        auto current=[&]() noexcept {
            const auto now=platform_monotonic_tick();
            if(!platform_within_deadline(now,floor,deadline))return false;
            floor=*now;return true;
        };
        auto admitted=[&]() noexcept {
            return current()&&authority_.check(authority_.context,domain,profile,deadline)&&
                current()&&hardware_.protected_root(hardware_.context)&&current();
        };
        if(!admitted())return false;
        WifiDeviceKey derived{};
        struct Wipe{WifiDeviceKey& key;~Wipe(){sodium_memzero(key.data(),key.size());}} wipe{derived};
        if(!hardware_.derive(hardware_.context,wifi_key_context(domain),derived)||
           !admitted()||std::all_of(derived.begin(),derived.end(),[](auto b){return b==0;}))return false;
        out=derived;guard.success=true;return true;
    }
public:
    WifiDeviceKeyOwner(std::uint64_t domain,WifiHardwareKeyPort hardware,WifiKeyReleaseAuthority authority) noexcept:
        domain_(domain),hardware_(hardware),authority_(authority){}
    WifiDeviceKeyOwner(WifiDeviceKeyOwner const&)=delete;
    WifiDeviceKeyOwner& operator=(WifiDeviceKeyOwner const&)=delete;
    [[nodiscard]] WifiStoredCredentialSource source() & noexcept {
        return {domain_,this,[](void* p,std::uint64_t domain,candidate::WifiProfileRecord profile,
            candidate::NetworkTick deadline,WifiDeviceKey& out) noexcept{
            return static_cast<WifiDeviceKeyOwner*>(p)->resolve(domain,profile,deadline,out);
        }};
    }
    WifiStoredCredentialSource source() &&=delete;
};
#ifdef ESP_PLATFORM
// Explicit existing key block; no discovery, eFuse writes or security
// configuration changes. The hardware root never enters software RAM.
// The derived AEAD key does enter RAM briefly under the release owner.
class SdkWifiHmacRoot final {
    const unsigned slot_;
    [[nodiscard]] bool protected_root() const noexcept {
#if defined(CONFIG_EFUSE_VIRTUAL) && CONFIG_EFUSE_VIRTUAL
        return false;
#else
        if(slot_>5||!esp_efuse_read_field_bit(ESP_EFUSE_SECURE_BOOT_EN)||
           !esp_efuse_is_flash_encryption_enabled())return false;
        const auto block=static_cast<esp_efuse_block_t>(static_cast<unsigned>(EFUSE_BLK_KEY0)+slot_);
        return esp_efuse_get_key_purpose(block)==ESP_EFUSE_KEY_PURPOSE_HMAC_UP&&
            esp_efuse_get_key_dis_read(block)&&esp_efuse_get_key_dis_write(block)&&
            esp_efuse_get_keypurpose_dis_write(block);
#endif
    }
    [[nodiscard]] bool derive(WifiKeyContext const& input,WifiDeviceKey& output) noexcept {
        sodium_memzero(output.data(),output.size());
        if(!protected_root()||psa_crypto_init()!=PSA_SUCCESS)return false;
        psa_key_attributes_t attributes=PSA_KEY_ATTRIBUTES_INIT;
        psa_set_key_type(&attributes,PSA_KEY_TYPE_HMAC);
        psa_set_key_bits(&attributes,256);
        psa_set_key_usage_flags(&attributes,PSA_KEY_USAGE_SIGN_MESSAGE);
        constexpr auto algorithm=PSA_ALG_HMAC(PSA_ALG_SHA_256);
        psa_set_key_algorithm(&attributes,algorithm);
        psa_set_key_lifetime(&attributes,PSA_KEY_LIFETIME_ESP_HMAC_VOLATILE);
        esp_hmac_opaque_key_t descriptor{};
        descriptor.efuse_key_id=static_cast<hmac_key_id_t>(slot_);
        psa_key_id_t handle{};
        const auto imported=psa_import_key(&attributes,reinterpret_cast<std::uint8_t const*>(&descriptor),
            sizeof(descriptor),&handle);
        psa_reset_key_attributes(&attributes);
        if(imported!=PSA_SUCCESS)return false;
        std::size_t length{};
        const auto result=psa_mac_compute(handle,algorithm,input.data(),input.size(),
            output.data(),output.size(),&length);
        const auto destroyed=psa_destroy_key(handle);
        if(result!=PSA_SUCCESS||destroyed!=PSA_SUCCESS||length!=output.size()||!protected_root()){
            sodium_memzero(output.data(),output.size());return false;
        }
        return true;
    }
public:
    explicit SdkWifiHmacRoot(unsigned slot) noexcept:slot_(slot){}
    SdkWifiHmacRoot(SdkWifiHmacRoot const&)=delete;
    SdkWifiHmacRoot& operator=(SdkWifiHmacRoot const&)=delete;
    [[nodiscard]] WifiHardwareKeyPort port() & noexcept {
        return {this,[](void* p) noexcept{return static_cast<SdkWifiHmacRoot*>(p)->protected_root();},
            [](void* p,WifiKeyContext const& input,WifiDeviceKey& output) noexcept{
                return static_cast<SdkWifiHmacRoot*>(p)->derive(input,output);
            }};
    }
    WifiHardwareKeyPort port() &&=delete;
};
#endif
}
#endif
