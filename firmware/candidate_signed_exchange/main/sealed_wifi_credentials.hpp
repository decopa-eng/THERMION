#pragma once
#include "station_trial_driver.hpp"
#include "platform_entropy.hpp"
#include "platform_clock.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <algorithm>
#include <sodium.h>
namespace thm::qualification {
// Existing-only encrypted record. No key persistence, namespace creation
// or implicit initialization. Writer requires explicit independent authority.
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
// Unauthenticated identity hint only; never use as a credential or grant.
// The writer must still authenticate the complete record before mutation.
[[nodiscard]] constexpr std::optional<candidate::WifiProfileRecord> sealed_wifi_identity_hint(
    SealedWifiCredentialBytes const& record,std::uint64_t domain) noexcept {
    if(!domain)return {};
    if(std::all_of(record.begin(),record.end(),[](auto b){return b==0;}))
        return candidate::WifiProfileRecord{};
    auto get=[&](std::size_t offset) constexpr noexcept {
        std::uint64_t value{};
        for(std::size_t i=0;i<8;++i)value=(value<<8)|record[offset+i];
        return value;
    };
    const candidate::WifiProfileRecord profile{get(16),get(24)};
    const auto header=sealed_wifi_header(domain,profile);
    if(!profile.generation||!profile.profile||!std::equal(header.begin(),header.end(),record.begin()))return {};
    return profile;
}
[[nodiscard]] inline bool decode_sealed_wifi_credentials(SealedWifiCredentialBytes const& record,
    std::uint64_t domain,candidate::WifiProfileRecord profile,SealedWifiCredentialKey const& key,StationCredentials& output) noexcept {
    sodium_memzero(&output,sizeof(output));
    if(!domain||!profile.generation||!profile.profile||
       std::all_of(key.begin(),key.end(),[](auto b){return b==0;})||sodium_init()<0)return false;
    const auto expected=sealed_wifi_header(domain,profile);
    if(!std::equal(expected.begin(),expected.end(),record.begin())||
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
[[nodiscard]] inline std::optional<SealedWifiCredentialBytes> sealed_wifi_snapshot(nvs_handle_t h) noexcept {
    SealedWifiCredentialBytes record{};
    std::size_t size=record.size();
    if(!h||nvs_get_blob(h,"sealed",record.data(),&size)!=ESP_OK||size!=record.size())return {};
    return record;
}
[[nodiscard]] inline std::optional<SealedWifiCredentialBytes> read_sealed_wifi_record() noexcept {
    nvs_handle_t h{};
    if(nvs_open_from_partition("thm_local","wifi_secret",NVS_READONLY,&h)!=ESP_OK||!h)return {};
    const auto record=sealed_wifi_snapshot(h);nvs_close(h);return record;
}
[[nodiscard]] inline bool read_sealed_wifi_credentials(std::uint64_t domain,
    candidate::WifiProfileRecord profile,SealedWifiCredentialKey const& key,StationCredentials& output) noexcept {
    sodium_memzero(&output,sizeof(output));
    const auto record=read_sealed_wifi_record();
    return record&&decode_sealed_wifi_credentials(*record,domain,profile,key,output);
}
enum class SealedWifiCommit : std::uint8_t { refused, committed, unknown };
struct SealedWifiWriteAuthority {
    void* context{};
    // Independent exclusive storage/flash owner; verifies the exact
    // selected durable profile and safe conditions through the deadline.
    bool (*check)(void*,std::uint64_t,candidate::WifiProfileRecord,candidate::NetworkTick) noexcept{};
};
// Standalone maintenance/provisioning owner. Existing slot must contain
// an explicitly provisioned zero marker or exact authenticated predecessor.
// Same-generation credential changes require a new profile generation.
// Caller supplies immutable trusted key and expected ciphertext, and
// wipes original credential buffers. No automatic repair or retry.
class BoundSealedWifiWriter;
class SealedWifiWriter final {
    friend class BoundSealedWifiWriter;
    bool attempted_{},busy_{};
    [[nodiscard,gnu::noinline]] SealedWifiCommit commit_until(std::uint64_t domain,
        candidate::WifiProfileRecord prior,candidate::WifiProfileRecord selected,
        SealedWifiCredentialBytes expected,SealedWifiCredentialKey key,
        std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,
        EntropyAuthorityPort entropy,SealedWifiWriteAuthority authority,
        candidate::NetworkTick start,candidate::NetworkTick deadline,bool approval) noexcept {
        using R=SealedWifiCommit;
        struct WipeKey{SealedWifiCredentialKey& key;~WipeKey(){sodium_memzero(key.data(),key.size());}} wipe_key{key};
        if(attempted_||busy_||!approval||!domain||!selected.generation||!selected.profile||
           !authority.context||!authority.check||start>=deadline||ssid.empty()||ssid.size()>32||
           password.size()<8||password.size()>63||
           std::any_of(ssid.begin(),ssid.end(),[](auto b){return b==0;})||
           std::any_of(password.begin(),password.end(),[](auto b){return b<0x20||b>0x7e;})||
           std::all_of(key.begin(),key.end(),[](auto b){return b==0;})||sodium_init()<0)return R::refused;
        attempted_=busy_=true;
        struct Clear{bool& b;~Clear(){b=false;}} clear{busy_};
        std::array<std::uint8_t,98> plain{};
        struct Wipe{void* p;std::size_t size;~Wipe(){sodium_memzero(p,size);}} wipe_plain{plain.data(),plain.size()};
        plain[0]=static_cast<std::uint8_t>(ssid.size());plain[1]=static_cast<std::uint8_t>(password.size());
        std::copy(ssid.begin(),ssid.end(),plain.begin()+2);std::copy(password.begin(),password.end(),plain.begin()+34);
        auto floor=start;
        auto current=[&]() noexcept {
            const auto now=platform_monotonic_tick();
            if(!platform_within_deadline(now,floor,deadline))return false;
            floor=*now;return true;
        };
        auto admitted=[&]() noexcept {
            return current()&&authority.check(authority.context,domain,selected,deadline)&&current();
        };
        const bool empty=std::all_of(expected.begin(),expected.end(),[](auto b){return b==0;});
        StationCredentials previous{};
        Wipe wipe_previous{&previous,sizeof(previous)};
        if(empty?(prior!=candidate::WifiProfileRecord{}):
           (!prior.generation||!prior.profile||prior.generation>selected.generation||
            (prior.generation==selected.generation&&prior!=selected)||
            !decode_sealed_wifi_credentials(expected,domain,prior,key,previous)))return R::refused;
        const bool same=prior==selected&&!empty;
        if(same&&(previous.ssid_size!=ssid.size()||previous.password_size!=password.size()||
            sodium_memcmp(previous.ssid.data(),plain.data()+2,32)!=0||
            sodium_memcmp(previous.password.data(),plain.data()+34,64)!=0))return R::refused;
        if(!admitted()||read_sealed_wifi_record()!=expected)return R::refused;
        if(same){
            return admitted()&&read_sealed_wifi_record()==expected&&current()?R::committed:R::refused;
        }
        PlatformEntropy rng(entropy);ChallengeEntropy nonce{};
        auto port=rng.port();
        if(!port.fill(port.context,nonce)||(!empty&&std::equal(nonce.begin(),nonce.end(),expected.begin()+32)))return R::refused;
        SealedWifiCredentialBytes next{};
        const auto header=sealed_wifi_header(domain,selected);
        std::copy(header.begin(),header.end(),next.begin());
        std::copy(nonce.begin(),nonce.end(),next.begin()+32);
        unsigned long long count{};
        if(crypto_aead_xchacha20poly1305_ietf_encrypt(next.data()+56,&count,
            plain.data(),plain.size(),header.data(),header.size(),nullptr,nonce.data(),key.data())!=0||
           count!=114)return R::refused;
        sodium_memzero(plain.data(),plain.size());sodium_memzero(&previous,sizeof(previous));
        if(!admitted())return R::refused;
        nvs_handle_t h{};
        if(nvs_open_from_partition("thm_local","wifi_secret",NVS_READWRITE,&h)!=ESP_OK||!h)return R::refused;
        struct Close{nvs_handle_t h;~Close(){if(h)nvs_close(h);}} close{h};
        if(sealed_wifi_snapshot(h)!=expected||!admitted()||sealed_wifi_snapshot(h)!=expected||!current())return R::refused;
        if(nvs_set_blob(h,"sealed",next.data(),next.size())!=ESP_OK||nvs_commit(h)!=ESP_OK||
           sealed_wifi_snapshot(h)!=next)return R::unknown;
        nvs_close(h);close.h=0;
        if(read_sealed_wifi_record()!=next||!admitted()||read_sealed_wifi_record()!=next||!current())return R::unknown;
        return R::committed;
    }
public:
    SealedWifiWriter() noexcept=default;
    SealedWifiWriter(SealedWifiWriter const&)=delete;
    SealedWifiWriter& operator=(SealedWifiWriter const&)=delete;
#ifdef THERMION_TEST_NVS
    // Raw-key qualification seam only; production-facing writer binds
    // the local key source and original deadline before invoking this core.
    [[nodiscard]] SealedWifiCommit commit(std::uint64_t domain,
        candidate::WifiProfileRecord prior,candidate::WifiProfileRecord selected,
        SealedWifiCredentialBytes expected,SealedWifiCredentialKey key,
        std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,
        EntropyAuthorityPort entropy,SealedWifiWriteAuthority authority,
        candidate::NetworkTick duration,bool approval) noexcept {
        struct Wipe{SealedWifiCredentialKey& key;~Wipe(){sodium_memzero(key.data(),key.size());}} wipe{key};
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
        if(!deadline)return SealedWifiCommit::refused;
        return commit_until(domain,prior,selected,expected,key,ssid,password,entropy,authority,*start,*deadline,approval);
    }
#endif
};
}
#endif
