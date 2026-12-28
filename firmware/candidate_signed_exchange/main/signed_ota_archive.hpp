#pragma once
#include "boot_confirmation.hpp"
#include "platform_clock.hpp"
namespace thm::qualification {
// Externally signed durable archive acknowledgement. Separate trust key
// from firmware signing; no local history inference or health promotion.
using OtaArchiveMessage=std::array<std::uint8_t,346>;
using OtaArchiveProof=std::array<std::uint8_t,410>;
static_assert(OtaArchiveMessage{}.size()==16+8+OtaSelectionJournalBytes{}.size()+1+2*(8+1+32));
static_assert(OtaArchiveProof{}.size()==OtaArchiveMessage{}.size()+64);
// Canonical offline transfer is exactly the existing signed proof bytes.
// A zero slot marker is a provisioning value, never a signed receipt.
[[nodiscard]] constexpr OtaArchiveProof empty_ota_archive_slot() noexcept {return {};}
[[nodiscard]] inline std::optional<OtaArchiveProof> decode_ota_archive_wire(
    std::span<std::uint8_t const> wire) noexcept {
    if(wire.size()!=OtaArchiveProof{}.size())return {};
    OtaArchiveProof bytes{};
    for(std::size_t i=0;i<bytes.size();++i)bytes[i]=wire[i];
    return bytes;
}
[[nodiscard]] inline bool distinct_ota_archive_key(std::uint64_t domain,
    std::array<std::uint8_t,32> const& archive,std::array<std::uint8_t,32> const& firmware) noexcept {
    return domain&&candidate::known_digest(archive)&&candidate::known_digest(firmware)&&archive!=firmware;
}
struct OtaArchiveSource {
    void* context{};
    std::optional<OtaArchiveProof> (*read)(void*) noexcept{};
};
[[nodiscard]] inline OtaArchiveMessage encode_ota_archive(std::uint64_t domain,
    OtaSelectionJournalBytes const& record,candidate::BootIdentity const& current,
    candidate::BootIdentity const& rejected,bool predecessor) noexcept {
    OtaArchiveMessage out{'T','H','M','-','O','T','A','-','A','R','C','H','-','V','1',0};
    std::size_t pos=16;
    auto u64=[&](std::uint64_t n) noexcept {
        for(unsigned i=0;i<8;++i)out[pos++]=static_cast<std::uint8_t>(n>>((7-i)*8));
    };
    auto identity=[&](candidate::BootIdentity const& b) noexcept {
        u64(b.generation);out[pos++]=static_cast<std::uint8_t>(b.slot);
        for(auto v:b.digest)out[pos++]=v;
    };
    u64(domain);
    for(auto b:record)out[pos++]=b;
    out[pos++]=predecessor?2:1;
    identity(current);identity(rejected);
    return out;
}
class SignedOtaArchive final {
    const std::uint64_t domain_;
    const std::array<std::uint8_t,32> key_;
    const OtaArchiveSource source_;
    const BootConfirmationAuthority health_;
    bool busy_{};
    struct Guard {bool& b;explicit Guard(bool& f) noexcept:b(f){b=true;}~Guard(){b=false;}};
    [[nodiscard]] std::optional<candidate::BootIdentity> verify(BootConfirmationSample const& s) noexcept {
        using namespace candidate;
        if(busy_||!domain_||!known_digest(key_)||!source_.context||!source_.read||!s.view.running)return {};
        Guard guard(busy_);
        const auto record=decode_selection_record(s.record);
        if(!record||record->completed!=s.view.journal_completed||
           s.view.sdk_validation!=BootValidation::confirmed)return {};
        const bool predecessor=s.view.phase==OtaRecoveryPhase::predecessor_running;
        if(!predecessor&&s.view.phase!=OtaRecoveryPhase::candidate_confirmed)return {};
        auto const& r=record->receipt.request;
        auto const& current=*s.view.running;
        if(current.generation<=r.rollback.generation||
           current.slot!=(predecessor?r.rollback.slot:r.image.target)||
           current.digest!=(predecessor?r.rollback.digest:r.image.digest))return {};
        const auto proof=source_.read(source_.context);
        if(!proof)return {};
        BootIdentity rejected{};
        if(predecessor){
            constexpr std::size_t start=16+8+OtaSelectionJournalBytes{}.size()+1+41;
            for(unsigned i=0;i<8;++i)rejected.generation=(rejected.generation<<8)|(*proof)[start+i];
            rejected.slot=static_cast<BootSlot>((*proof)[start+8]);
            for(std::size_t i=0;i<rejected.digest.size();++i)rejected.digest[i]=(*proof)[start+9+i];
            if(rejected.generation<=r.rollback.generation||rejected.generation>=current.generation||
               rejected.slot!=r.image.target||rejected.digest!=r.image.digest)return {};
        }
        const auto expected=encode_ota_archive(domain_,s.record,current,rejected,predecessor);
        if(sodium_init()<0||sodium_memcmp(expected.data(),proof->data(),expected.size())!=0||
           crypto_sign_verify_detached(proof->data()+expected.size(),expected.data(),expected.size(),key_.data())!=0)return {};
        return predecessor?rejected:current;
    }
    [[nodiscard]] bool check(BootConfirmationSample const& s,candidate::Tick now) noexcept {
        if(busy_||!health_.context||!health_.check||!s.view.observed_at||!s.view.completed_at||
           *s.view.completed_at<*s.view.observed_at||*s.view.completed_at>now)return false;
        const auto before=verify(s);
        if(!before)return false;
        {
            Guard guard(busy_);
            if(!health_.check(health_.context,s,now))return false;
        }
        return verify(s)==before;
    }
public:
    SignedOtaArchive(std::uint64_t domain,std::array<std::uint8_t,32> key,
        OtaArchiveSource source,BootConfirmationAuthority health) noexcept:
        domain_(domain),key_(key),source_(source),health_(health){}
    SignedOtaArchive(SignedOtaArchive const&)=delete;
    SignedOtaArchive& operator=(SignedOtaArchive const&)=delete;
    [[nodiscard]] BootRetirementAuthority port() & noexcept {
        return {this,[](void* p,BootConfirmationSample const& s,candidate::Tick now) noexcept{
            return static_cast<SignedOtaArchive*>(p)->check(s,now);
        },[](void* p,BootConfirmationSample const& s,candidate::Tick) noexcept -> std::optional<candidate::BootIdentity>{
            if(s.view.phase!=OtaRecoveryPhase::predecessor_running)return {};
            return static_cast<SignedOtaArchive*>(p)->verify(s);
        },[](void* p,BootConfirmationSample const& s,candidate::Tick) noexcept{
            const auto record=decode_selection_record(s.record);
            return record&&!record->completed&&static_cast<SignedOtaArchive*>(p)->verify(s).has_value();
        }};
    }
    BootRetirementAuthority port() &&=delete;
};
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
// Existing-only local receipt cache; external archive retains original
// transaction before signing. No namespace creation or local signing.
class NvsOtaArchiveSource final {
    [[nodiscard]] static std::optional<OtaArchiveProof> read() noexcept {
        nvs_handle_t h{};
        if(nvs_open_from_partition("thm_local","ota_archive",NVS_READONLY,&h)!=ESP_OK||!h)return {};
        OtaArchiveProof proof{};std::size_t size=proof.size();
        const auto result=nvs_get_blob(h,"ack",proof.data(),&size);
        nvs_close(h);
        if(result!=ESP_OK||size!=proof.size())return {};
        return proof;
    }
public:
    [[nodiscard]] OtaArchiveSource port() & noexcept {
        return {this,[](void*) noexcept{return read();}};
    }
    OtaArchiveSource port() &&=delete;
};
// Explicit serialized import into an existing provisioned cache. The
// caller supplies fresh independently verified boot recovery and exclusive
// local authority. Zero marker is provisioned externally, not created here.
// No signing, archive deletion, boot verdict or journal mutation.
struct OtaArchiveObservation {
    void* context{};
    std::optional<BootConfirmationSample> (*sample)(void*,candidate::Tick deadline) noexcept{};
};
class NvsOtaArchiveCache final {
    const std::uint64_t domain_;
    const std::array<std::uint8_t,32> key_;
    bool attempted_{},busy_{};
    static std::optional<OtaArchiveProof> read(nvs_handle_t h) noexcept {
        OtaArchiveProof bytes{};std::size_t size=bytes.size();
        if(nvs_get_blob(h,"ack",bytes.data(),&size)!=ESP_OK||size!=bytes.size())return {};
        return bytes;
    }
    bool older(OtaArchiveProof const& old,OtaArchiveProof const& next,
        candidate::BootIdentity const& running) const noexcept {
        if(old==empty_ota_archive_slot()||old==next)return true;
        // Domain-separated signed prior acknowledgement; never replace a
        // different acknowledgement of the same or a newer boot generation.
        for(std::size_t i=0;i<24;++i)if(old[i]!=next[i])return false;
        if(crypto_sign_verify_detached(old.data()+OtaArchiveMessage{}.size(),old.data(),
            OtaArchiveMessage{}.size(),key_.data())!=0)return false;
        constexpr std::size_t offset=16+8+OtaSelectionJournalBytes{}.size()+1;
        std::uint64_t generation{};
        for(unsigned i=0;i<8;++i)generation=(generation<<8)|old[offset+i];
        return generation&&generation<running.generation;
    }
public:
    NvsOtaArchiveCache(std::uint64_t domain,std::array<std::uint8_t,32> key) noexcept:domain_(domain),key_(key){}
    NvsOtaArchiveCache(NvsOtaArchiveCache const&)=delete;
    NvsOtaArchiveCache& operator=(NvsOtaArchiveCache const&)=delete;
    [[nodiscard]] ManifestCommit import(OtaArchiveProof expected,OtaArchiveProof proof,
        OtaArchiveObservation observation,BootConfirmationAuthority health,
        candidate::Tick duration,bool approval) noexcept {
        using namespace candidate;
        using R=ManifestCommit;
        if(busy_||attempted_||!approval||!domain_||!known_digest(key_)||!duration||
           !observation.context||!observation.sample||!health.context||!health.check)return R::refused;
        struct Guard {bool& b;explicit Guard(bool& f) noexcept:b(f){b=true;}~Guard(){b=false;}} busy(busy_);
        attempted_=true;
        auto floor=platform_monotonic_tick();
        const auto deadline=platform_deadline(floor,duration);
        if(!deadline)return R::refused;
        auto now=[&]() noexcept -> std::optional<Tick>{
            const auto t=platform_monotonic_tick();
            if(!t||*t<*floor||*t>=*deadline)return {};
            floor=t;return t;
        };
        // Verify the exact supplied bytes using the same verifier as the
        // retirement reader, but do not turn archive proof into health.
        // Own snapshots across callbacks; the bytes verified are the
        // very same bytes persisted, even if caller storage changes.
        SignedOtaArchive verifier(domain_,key_,{&proof,[](void* p) noexcept{
            return std::optional{*static_cast<OtaArchiveProof*>(p)};
        }},health);
        const auto grant=verifier.port();
        std::optional<BootConfirmationSample> initial;
        auto authorized=[&]() noexcept{
            const auto began=now();
            if(!began)return false;
            const auto sample=observation.sample(observation.context,*deadline);
            const auto t=now();
            if(!sample||!t||!sample->view.running||!sample->view.observed_at||!sample->view.completed_at||
               *sample->view.observed_at<*began||*sample->view.completed_at<*sample->view.observed_at||
               *sample->view.completed_at>*t)return false;
            if(initial&&(sample->record!=initial->record||sample->view.running!=initial->view.running||
               sample->view.phase!=initial->view.phase))return false;
            if(!grant.check(grant.context,*sample,*t)||!now())return false;
            if(!initial)initial=sample;
            return true;
        };
        if(!authorized()||!older(expected,proof,*initial->view.running))return R::refused;
        NvsOtaArchiveSource existing;
        const auto source=existing.port();
        if(source.read(source.context)!=expected||!authorized())return R::refused;
        if(expected==proof)return source.read(source.context)==proof&&now()?R::committed:R::refused;
        {
            nvs_handle_t h{};
            if(nvs_open_from_partition("thm_local","ota_archive",NVS_READWRITE,&h)!=ESP_OK||!h)return R::refused;
            struct Close {nvs_handle_t h;~Close(){nvs_close(h);}} close{h};
            if(read(h)!=expected||!now())return R::refused;
            if(nvs_set_blob(h,"ack",proof.data(),proof.size())!=ESP_OK||
               nvs_commit(h)!=ESP_OK||read(h)!=proof)return R::unknown;
        }
        if(source.read(source.context)!=proof||!authorized()||
           source.read(source.context)!=proof||!now())return R::unknown;
        return R::committed;
    }
    // The transfer contains no live authority. Local approval, a fresh
    // observation and exact prior cache snapshot are still mandatory.
    [[nodiscard]] ManifestCommit import_wire(std::span<std::uint8_t const> expected,
        std::span<std::uint8_t const> proof,OtaArchiveObservation observation,
        BootConfirmationAuthority health,candidate::Tick duration,bool approval) noexcept {
        if(!approval||busy_||attempted_)return ManifestCommit::refused;
        const auto old=decode_ota_archive_wire(expected),next=decode_ota_archive_wire(proof);
        if(!old||!next||*next==empty_ota_archive_slot())return ManifestCommit::refused;
        return import(*old,*next,observation,health,duration,approval);
    }
};
#ifdef ESP_PLATFORM
// Actual signed SDK/journal observations, not a caller-stamped snapshot.
// Exclusive maintenance ownership and explicit approval still required.
class SdkOtaArchiveReceiver final {
    SdkBootConfirmation& boot_;
    const std::uint64_t domain_;
    const std::array<std::uint8_t,32> key_;
    const bool trust_configured_;
    NvsOtaArchiveCache cache_;
    bool busy_{};
    struct Guard {bool& b;explicit Guard(bool& f) noexcept:b(f){b=true;}~Guard(){b=false;}};
    [[nodiscard]] OtaArchiveObservation observation() noexcept {
        return {&boot_,[](void* p,candidate::Tick deadline) noexcept{
            return static_cast<SdkBootConfirmation*>(p)->sample(deadline);
        }};
    }
public:
    SdkOtaArchiveReceiver(SdkBootConfirmation& boot,std::uint64_t domain,
        std::array<std::uint8_t,32> key) noexcept:boot_(boot),domain_(domain),key_(key),
        trust_configured_(distinct_ota_archive_key(domain,key,boot.policy_.trusted_key)),cache_(domain,key){}
    SdkOtaArchiveReceiver(SdkOtaArchiveReceiver const&)=delete;
    SdkOtaArchiveReceiver& operator=(SdkOtaArchiveReceiver const&)=delete;
    [[nodiscard]] ManifestCommit import(OtaArchiveProof const& expected,OtaArchiveProof const& proof,
        BootConfirmationAuthority authority,candidate::Tick duration,bool approval) noexcept {
        return import_wire(expected,proof,authority,duration,approval);
    }
    [[nodiscard]] [[gnu::noinline]] ManifestCommit import_wire(std::span<std::uint8_t const> expected,
        std::span<std::uint8_t const> proof,BootConfirmationAuthority authority,
        candidate::Tick duration,bool approval) noexcept {
        if(!trust_configured_||busy_)return ManifestCommit::refused;
        Guard guard(busy_);
        return cache_.import_wire(expected,proof,observation(),authority,duration,approval);
    }
    // Shared configured trust and fresh durable proof; no raw authority
    // injection into the actual SDK retirement backend.
    [[nodiscard]] [[gnu::noinline]] BootRetirementResult retire(BootConfirmationAuthority authority,
        candidate::Tick duration,bool approval) noexcept {
        if(busy_||!trust_configured_||!approval)return BootRetirementResult::refused;
        Guard guard(busy_);
        return boot_.retire(domain_,key_,authority,duration,approval);
    }
};
#endif
#endif
}
