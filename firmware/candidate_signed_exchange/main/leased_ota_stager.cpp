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
    if(!finished||*finished>=request.intent.expiry||phase!=MaintenancePhase::lease_released)return R::unknown;
    staged_=OtaStagedReceipt{request,*ticket,{image.manifest,image.signature},*finished};
    return R::staged_verified;
}
OtaSelectionResult LeasedOtaStager::select(OtaSelectionBackend backend,OtaSelectionAuthority authority,bool approval) noexcept {
    using R=OtaSelectionResult;
    if(busy_||selection_attempted_||!staged_||!approval||!backend.context||!backend.revalidate||
       !backend.prepare||!backend.choose||!backend.read_selected||!backend.complete||
       !authority.context||!authority.check)return R::refused;
    struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}} guard(busy_);
    selection_attempted_=true;
    const auto receipt=*staged_;staged_.reset(); // consume even on refusal
    auto floor=receipt.completed_at;
    auto now=[&]() noexcept -> std::optional<Tick>{
        const auto t=authority_.clock(authority_.context);
        if(!t||*t<floor||*t>=receipt.request.intent.expiry)return {};
        floor=*t;return t;
    };
    auto allowed=[&](bool before_choice) noexcept {
        const auto tick=now();
        if(!tick||(before_choice&&!owner_.selection_ready(receipt.request,receipt.ticket,tick))||
           !authority.check(authority.context,receipt,*tick))return false;
        return now().has_value();
    };
    if(!allowed(true)||!backend.revalidate(backend.context,receipt)||!allowed(true))return R::refused;
    const auto prepared=backend.prepare(backend.context,receipt);
    if(prepared!=ManifestCommit::committed)
        return prepared==ManifestCommit::refused?R::refused:R::unknown;
    // Once a pending record exists, every failure is unresolved. Never
    // retry or compensate the selector; recovery needs the durable record.
    if(!allowed(true)||!backend.revalidate(backend.context,receipt)||!allowed(true))return R::unknown;
    if(!backend.choose(backend.context,receipt)||!allowed(false)||
       !backend.read_selected(backend.context,receipt)||!allowed(false))return R::unknown;
    if(backend.complete(backend.context,receipt)!=ManifestCommit::committed||!allowed(false))return R::unknown;
    // Re-read after durable completion; publication records the original
    // completed observation, not a timestamp refreshed by a later reader.
    if(!backend.read_selected(backend.context,receipt)||!allowed(false))return R::unknown;
    const auto observed=now();
    if(!observed)return R::unknown;
    selected_=SelectionEvidence{receipt.ticket,receipt.request.image,*observed};
    return R::selected;
}
SelectionEvidencePort LeasedOtaStager::selection_port() & noexcept {
    return {this,[](void* p) noexcept{
        auto& self=*static_cast<LeasedOtaStager*>(p);
        return self.busy_?std::nullopt:self.selected_;
    }};
}
}
