#pragma once
#include "signed_ota_archive.hpp"
#include "platform_clock.hpp"
namespace thm::qualification {
// External authority only. The history provider must independently certify
// the exact message, and the store must acknowledge durable retention.
// No private key is retained here or in the device.
struct OtaArchiveIssuerBackend {
    void* context{};
    bool (*authorize)(void*,OtaArchiveMessage const&,candidate::Tick) noexcept{};
    ManifestCommit (*persist)(void*,OtaArchiveMessage const&) noexcept{};
    std::optional<OtaArchiveMessage> (*read)(void*,OtaArchiveMessage const&) noexcept{};
    std::optional<candidate::ImageSignature> (*sign)(void*,OtaArchiveMessage const&) noexcept{};
    std::optional<candidate::Tick> (*clock)(void*) noexcept{};
};
enum class OtaArchiveIssueStatus : std::uint8_t { refused,unknown,issued };
struct OtaArchiveIssueResult {
    OtaArchiveIssueStatus status{OtaArchiveIssueStatus::refused};
    std::optional<OtaArchiveProof> proof{};
};
class OtaArchiveIssuer final {
    const std::uint64_t domain_;
    const std::array<std::uint8_t,32> key_;
    const OtaArchiveIssuerBackend backend_;
    bool attempted_{},busy_{};
public:
    OtaArchiveIssuer(std::uint64_t domain,std::array<std::uint8_t,32> key,
        OtaArchiveIssuerBackend backend) noexcept:domain_(domain),key_(key),backend_(backend){}
    OtaArchiveIssuer(OtaArchiveIssuer const&)=delete;
    OtaArchiveIssuer& operator=(OtaArchiveIssuer const&)=delete;
    [[nodiscard]] OtaArchiveIssueResult issue(OtaSelectionJournalBytes const& raw,
        candidate::BootIdentity const& current,candidate::BootIdentity const& rejected,
        bool predecessor,candidate::Tick duration,bool approval) noexcept {
        using namespace candidate;
        using S=OtaArchiveIssueStatus;
        if(busy_||attempted_||!approval||!domain_||!known_digest(key_)||!duration||
           !backend_.context||!backend_.authorize||!backend_.persist||!backend_.read||
           !backend_.sign||!backend_.clock)return {};
        struct Guard {bool& b;explicit Guard(bool& f) noexcept:b(f){b=true;}~Guard(){b=false;}} guard(busy_);
        attempted_=true;
        const auto record=decode_selection_record(raw);
        if(!record)return {};
        auto const& r=record->receipt.request;
        if(current.generation<=r.rollback.generation||
           current.slot!=(predecessor?r.rollback.slot:r.image.target)||
           current.digest!=(predecessor?r.rollback.digest:r.image.digest))return {};
        if(predecessor){
            if(rejected.generation<=r.rollback.generation||rejected.generation>=current.generation||
               rejected.slot!=r.image.target||rejected.digest!=r.image.digest)return {};
        }else if(rejected!=BootIdentity{})return {};
        const auto message=encode_ota_archive(domain_,raw,current,rejected,predecessor);
        auto floor=backend_.clock(backend_.context);
        const auto deadline=platform_deadline(floor,duration);
        if(!deadline)return {};
        auto now=[&]() noexcept -> std::optional<Tick>{
            const auto tick=backend_.clock(backend_.context);
            if(!tick||*tick<*floor||*tick>=*deadline)return {};
            floor=tick;return tick;
        };
        if(!backend_.authorize(backend_.context,message,*floor)||!now())return {};
        const auto stored=backend_.persist(backend_.context,message);
        if(stored==ManifestCommit::refused)return {};
        if(stored!=ManifestCommit::committed||!now()||
           backend_.read(backend_.context,message)!=message)return {S::unknown,{}};
        const auto admitted=now();
        if(!admitted||!backend_.authorize(backend_.context,message,*admitted)||
           !now()||backend_.read(backend_.context,message)!=message||!now())return {S::unknown,{}};
        const auto signature=backend_.sign(backend_.context,message);
        if(!signature||!now()||sodium_init()<0||
           crypto_sign_verify_detached(signature->data(),message.data(),message.size(),key_.data())!=0||
           backend_.read(backend_.context,message)!=message)return {S::unknown,{}};
        // Signing may block or revoke admission. Do not publish a proof
        // unless the same independent history authority still agrees,
        // and the archive remains intact after that final callback.
        const auto final=now();
        if(!final||!backend_.authorize(backend_.context,message,*final)||!now()||
           backend_.read(backend_.context,message)!=message||!now())return {S::unknown,{}};
        OtaArchiveProof proof{};
        std::size_t pos=0;
        for(auto b:message)proof[pos++]=b;
        for(auto b:*signature)proof[pos++]=b;
        return {S::issued,proof};
    }
};
}
