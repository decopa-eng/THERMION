#include "leased_ota_stager.hpp"
#include <sodium.h>
namespace thm::qualification {
using namespace candidate;
OtaStageResult LeasedOtaStager::stage(UpdateRequest const& request,SignedImageView image,bool approval) noexcept {
    using R=OtaStageResult;
    if(attempted_||busy_||!approval||!backend_.context||!backend_.begin||!backend_.write||
       !backend_.finish||!backend_.read||!backend_.abort||!backend_.persist_manifest||
       !authority_.context||!authority_.check||
       !authority_.clock||image.manifest.image!=request.image||image.manifest.rollback!=request.rollback)
        return R::refused;
    struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}} guard(busy_);
    std::optional<Tick> floor{};
    bool clock_failed=false;
    auto now=[&]() noexcept -> std::optional<Tick>{
        const auto t=authority_.clock(authority_.context);
        if(clock_failed||!t||(floor&&*t<*floor)){clock_failed=true;return {};}
        floor=t;return t;
    };
    SignedImageVerifier verifier(policy_,{&image,[](void* p) noexcept {
        return std::optional{*static_cast<SignedImageView*>(p)};
    }});
    if(!verifier.current(now()))return R::refused;
    auto tick=now();
    if(!tick||*tick>=request.intent.expiry)return R::refused;
    const auto ticket=owner_.request(request,tick);
    if(!ticket)return R::refused;
    attempted_=true;
    bool backend_attempted=false;
    auto allowed=[&]() noexcept {
        tick=now();
        if(!tick||*tick>=request.intent.expiry||owner_.poll(tick)!=LeaseResult::held||
           !authority_.check(authority_.context,request,*ticket,*tick))return false;
        // The admission callback may itself take time. Never start the
        // next SDK call after the absolute intent expiry.
        const auto after=now();
        return after&&*after<request.intent.expiry;
    };
    auto drain=[&]() noexcept {
        // Cancel before backend cleanup; even an invalid clock must not
        // prevent releasing a known SDK handle. Never claim clean release
        // on unknown cleanup or clock failure.
        (void)owner_.cancel(*ticket,now());
        const bool quiet=!backend_attempted||backend_.abort(backend_.context);
        const auto t=now();
        if(owner_.complete(*ticket,quiet,t)!=LeaseResult::released)return R::unknown;
        return owner_.status_port().current(t).phase==MaintenancePhase::drained_released?
            R::aborted:R::unknown;
    };
    if(!allowed())return drain();
    backend_attempted=true;
    if(!backend_.begin(backend_.context,request)||!allowed())return drain();
    for(std::size_t offset=0;offset<image.bytes.size();){
        const auto count=image.bytes.size()-offset<1024U?image.bytes.size()-offset:1024U;
        if(!backend_.write(backend_.context,image.bytes.subspan(offset,count))||!allowed())return drain();
        offset+=count;
    }
    if(!backend_.finish(backend_.context)||!allowed())return drain();
    crypto_hash_sha256_state hash{};
    if(crypto_hash_sha256_init(&hash)!=0)return drain();
    std::array<std::uint8_t,256> buffer{};
    for(std::size_t offset=0;offset<image.bytes.size();){
        const auto count=image.bytes.size()-offset<buffer.size()?image.bytes.size()-offset:buffer.size();
        if(!backend_.read(backend_.context,offset,std::span(buffer).first(count))||
           !allowed()||crypto_hash_sha256_update(&hash,buffer.data(),count)!=0)return drain();
        offset+=count;
    }
    ImageDigest actual{};
    if(crypto_hash_sha256_final(&hash,actual.data())!=0||
       sodium_memcmp(actual.data(),request.image.digest.data(),actual.size())!=0||!allowed())return drain();
    const auto manifest=backend_.persist_manifest(backend_.context,request,{image.manifest,image.signature});
    if(manifest!=ManifestCommit::committed){
        const auto cleanup=drain();
        // Quiescent cleanup is not a definitive persistent record result.
        return manifest==ManifestCommit::refused?cleanup:R::unknown;
    }
    if(!allowed())return drain();
    if(owner_.complete(*ticket,true,tick)!=LeaseResult::released)return drain();
    const auto phase=owner_.status_port().current(tick).phase;
    const auto finished=now();
    return finished&&*finished<request.intent.expiry&&phase==MaintenancePhase::lease_released?
        R::staged_verified:R::unknown;
}
}
