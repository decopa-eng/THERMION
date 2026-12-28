#pragma once
#include "station_trial_driver.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <algorithm>
#include <sodium.h>
namespace thm::qualification {
// Existing-only, externally provisioned encrypted record. No key
// persistence, encryption/nonce generation, initialization or write.
// Device domain and expected profile generation come from the trusted
// local owner; this record is not an anti-rollback anchor.
// V1: 32-byte authenticated header, 24-byte XChaCha nonce, 98-byte
// canonical credential plaintext and 16-byte authentication tag.
using SealedWifiCredentialKey=std::array<std::uint8_t,32>;
using SealedWifiCredentialBytes=std::array<std::uint8_t,170>;
static_assert(crypto_aead_xchacha20poly1305_ietf_KEYBYTES==32&&
    crypto_aead_xchacha20poly1305_ietf_NPUBBYTES==24&&
    crypto_aead_xchacha20poly1305_ietf_ABYTES==16);
[[nodiscard]] constexpr std::array<std::uint8_t,32> sealed_wifi_header(
    std::uint64_t domain,candidate::WifiProfileRecord profile) noexcept {
    std::array<std::uint8_t,32> b{'T','H','M','W','I','F','1',0};
    std::size_t pos=8;
    for(auto value:{domain,profile.generation,profile.profile})
        for(unsigned i=0;i<8;++i)b[pos++]=static_cast<std::uint8_t>(value>>((7-i)*8));
    return b;
}
[[nodiscard]] inline bool read_sealed_wifi_credentials(std::uint64_t domain,
    candidate::WifiProfileRecord profile,SealedWifiCredentialKey const& key,StationCredentials& output) noexcept {
    sodium_memzero(&output,sizeof(output));
    if(!domain||!profile.generation||!profile.profile||
       std::all_of(key.begin(),key.end(),[](auto b){return b==0;})||sodium_init()<0)return false;
    nvs_handle_t handle{};
    if(nvs_open_from_partition("thm_local","wifi_secret",NVS_READONLY,&handle)!=ESP_OK||!handle)return false;
    SealedWifiCredentialBytes record{};
    std::size_t size=record.size();
    const auto result=nvs_get_blob(handle,"sealed",record.data(),&size);
    nvs_close(handle);
    const auto expected=sealed_wifi_header(domain,profile);
    if(result!=ESP_OK||size!=record.size()||!std::equal(expected.begin(),expected.end(),record.begin())||
       std::all_of(record.begin()+32,record.begin()+56,[](auto b){return b==0;}))return false;
    std::array<std::uint8_t,98> plain{};
    struct Wipe{decltype(plain)& b;~Wipe(){sodium_memzero(b.data(),b.size());}} wipe{plain};
    unsigned long long count{};
    if(crypto_aead_xchacha20poly1305_ietf_decrypt(plain.data(),&count,nullptr,
        record.data()+56,114,record.data(),32,record.data()+32,key.data())!=0||
       count!=plain.size())return false;
    const std::size_t ssid=plain[0],password=plain[1];
    if(!ssid||ssid>32||password<8||password>63)return false;
    for(std::size_t i=0;i<32;++i)
        if((i<ssid)==(plain[2+i]==0))return false;
    for(std::size_t i=0;i<64;++i){
        const auto b=plain[34+i];
        if(i<password?(b<0x20||b>0x7e):b!=0)return false;
    }
    std::copy_n(plain.begin()+2,ssid,output.ssid.begin());
    std::copy_n(plain.begin()+34,password,output.password.begin());
    output.ssid_size=ssid;output.password_size=password;
    return true;
}
}
#endif
