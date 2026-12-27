#pragma once
#include "thm/signed_image_verifier.hpp"
#include "thm/configured_update_owner.hpp"
#include "thm/flash_completion_witness.hpp"
#include "thm/boot_evidence_owner.hpp"
// The same RAM-only lifecycle is qualified with either crypto backend.
// ESP32-C3 and the isolated native target-equivalent profiles use sodium.
#if defined(ESP_PLATFORM) || defined(THERMION_SIM_UPDATE_SODIUM)
#include <sodium.h>
#else
#include <openssl/evp.h>
#endif
#include <limits>
#include <algorithm>
namespace thm::candidate {
enum class SimUpdatePhase : std::uint8_t { idle, writing, selected, pending, confirmed, rolled_back, aborted, unknown };
enum class SimBootVerdict : std::uint8_t { healthy, failed, unknown };
// Native RAM-only executor. Single transaction per lifetime, serialized calls.
// No physical driver, durable journal, reboot, or production trust provisioning.
template<std::size_t Capacity>
class SimulatedUpdateExecutor final {
    static_assert(Capacity>0);
    struct Slot { std::array<std::uint8_t,Capacity> bytes{}; std::size_t size{}; };
    Slot original_{},candidate_{},staging_{};
    BootEvidence boot_{};
    SignedImageManifest manifest_{};
    ImageSignature signature_{};
    std::optional<SelectionEvidence> selection_{};
    std::optional<FlashTicket> ticket_{};
    std::optional<UpdateRequest> request_{};
    std::optional<Tick> last_now_{};
    Tick boot_deadline_{};
    SimUpdatePhase phase_{SimUpdatePhase::idle};
    MaintenanceConfigPort config_;
    FlashLeaseOwner lease_;
    FlashCompletionWitness completion_{lease_};
    SignedImageVerifier verifier_;
    BootEvidenceOwner platform_;
    MaintenanceSession maintenance_;
    UpdateRequestOwner update_;
    ConfiguredUpdateOwner configured_;
    [[nodiscard]] static bool digest_matches(Slot const& slot,ImageDigest const& expected) noexcept {
        ImageDigest actual{};
#if defined(ESP_PLATFORM) || defined(THERMION_SIM_UPDATE_SODIUM)
        static_assert(crypto_hash_sha256_BYTES==ImageDigest{}.size());
        return slot.size&&sodium_init()>=0&&
            crypto_hash_sha256(actual.data(),slot.bytes.data(),static_cast<unsigned long long>(slot.size))==0&&
            sodium_memcmp(actual.data(),expected.data(),actual.size())==0;
#else
        unsigned size{};
        return slot.size&&EVP_Digest(slot.bytes.data(),slot.size,actual.data(),&size,EVP_sha256(),nullptr)==1&&
            size==actual.size()&&actual==expected;
#endif
    }
    constexpr void discard() noexcept {candidate_={};staging_={};}
    [[nodiscard]] bool clock(std::optional<Tick> now) noexcept {
        if(phase_==SimUpdatePhase::unknown)return false;
        if(!now||(last_now_&&*now<*last_now_)){
            if(phase_==SimUpdatePhase::writing){(void)configured_.poll(std::nullopt);discard();}
            phase_=SimUpdatePhase::unknown;return false;
        }
        last_now_=now;boot_.observed_at=*now;return true;
    }
    void drain(Tick now) noexcept {
        discard();
        // Clearing staging makes the real transfer provider refuse, so the
        // existing update/maintenance stack retires authority before cleanup.
        (void)configured_.poll(now);
        if(!ticket_||configured_.complete(*ticket_,true,now)!=LeaseResult::released){
            phase_=SimUpdatePhase::unknown;return;
        }
        auto s=configured_.status_port().current(now);
        phase_=s.phase==MaintenancePhase::drained_released?SimUpdatePhase::aborted:SimUpdatePhase::unknown;
    }
    [[nodiscard]] bool rollback(Tick now) noexcept {
        if(!request_||!digest_matches(original_,request_->rollback.digest)||!config_.compatible(*request_,now)){
            phase_=SimUpdatePhase::unknown;return false;
        }
        boot_.validation=BootValidation::rejected;
        (void)configured_.observe(now);
        ++boot_.running.generation;boot_.running.slot=request_->rollback.slot;boot_.running.digest=request_->rollback.digest;
        boot_.validation=BootValidation::confirmed;
        auto s=configured_.observe(now);
        if(s.phase!=MaintenancePhase::rolled_back){phase_=SimUpdatePhase::unknown;return false;}
        phase_=SimUpdatePhase::rolled_back;discard();return true;
    }
public:
    SimulatedUpdateExecutor(ImageTrustPolicy policy,BootIdentity initial,std::span<std::uint8_t const> original,
        MaintenanceIntentPort modes,MaintenanceAdmissionPort safety,MaintenanceConfigPort config) noexcept:
        config_(config),verifier_(policy,{this,[](void* p) noexcept -> std::optional<SignedImageView>{
            auto& s=*static_cast<SimulatedUpdateExecutor*>(p);
            if(!s.staging_.size)return {};
            return SignedImageView{s.manifest_,s.signature_,std::span(s.staging_.bytes).first(s.staging_.size)};
        }}),platform_({this,[](void* p) noexcept -> std::optional<BootEvidence>{
            auto& s=*static_cast<SimulatedUpdateExecutor*>(p);
            if(s.phase_==SimUpdatePhase::unknown)return {};
            return s.boot_;
        }}),maintenance_(modes,safety,completion_.port()),update_(maintenance_,platform_.port(),verifier_.port()),
        configured_(update_,config_,platform_.port(),{this,[](void* p) noexcept{
            return static_cast<SimulatedUpdateExecutor*>(p)->selection_;
        }},completion_.evidence()){
        if(original.empty()||original.size()>Capacity||!initial.generation||!known_slot(initial.slot)||
           initial.generation>std::numeric_limits<std::uint64_t>::max()-2){phase_=SimUpdatePhase::unknown;return;}
        std::copy(original.begin(),original.end(),original_.bytes.begin());original_.size=original.size();
        if(!digest_matches(original_,initial.digest)){phase_=SimUpdatePhase::unknown;return;}
        boot_={initial,0,BootValidation::confirmed,BootSecurity::verified,true};
    }
    SimulatedUpdateExecutor(SimulatedUpdateExecutor const&)=delete;
    SimulatedUpdateExecutor& operator=(SimulatedUpdateExecutor const&)=delete;
    [[nodiscard]] SimUpdatePhase phase() const noexcept{return phase_;}
    [[nodiscard]] std::size_t written() const noexcept{return candidate_.size;}
    [[nodiscard]] std::optional<BootIdentity> running() const noexcept {
        return phase_==SimUpdatePhase::unknown?std::nullopt:std::optional{boot_.running};
    }
    [[nodiscard]] std::optional<FlashTicket> begin(UpdateRequest const& r,SignedImageView image,std::optional<Tick> now) noexcept {
        if(!clock(now)||phase_!=SimUpdatePhase::idle||image.bytes.empty()||image.bytes.size()>Capacity||
           image.manifest.image!=r.image||image.manifest.rollback!=r.rollback)return {};
        manifest_=image.manifest;signature_=image.signature;
        std::copy(image.bytes.begin(),image.bytes.end(),staging_.bytes.begin());staging_.size=image.bytes.size();
        ticket_=configured_.request(r,now);
        if(!ticket_){discard();return {};}
        request_=r;phase_=SimUpdatePhase::writing;return ticket_;
    }
    [[nodiscard]] bool write(FlashTicket t,std::size_t offset,std::size_t count,std::optional<Tick> now) noexcept {
        if(!clock(now)||phase_!=SimUpdatePhase::writing)return false;
        if(configured_.poll(now)!=LeaseResult::held){drain(*now);return false;}
        if(ticket_!=t)return false;
        if(offset!=candidate_.size||!count||offset>staging_.size||count>staging_.size-offset){drain(*now);return false;}
        for(std::size_t i=0;i<count;++i)candidate_.bytes[offset+i]=staging_.bytes[offset+i];
        candidate_.size+=count;return true;
    }
    [[nodiscard]] bool abort(FlashTicket t,std::optional<Tick> now) noexcept {
        if(!clock(now)||phase_!=SimUpdatePhase::writing||ticket_!=t)return false;
        drain(*now);return phase_==SimUpdatePhase::aborted;
    }
    [[nodiscard]] bool finish(FlashTicket t,std::optional<Tick> now) noexcept {
        if(!clock(now)||phase_!=SimUpdatePhase::writing)return false;
        if(configured_.poll(now)!=LeaseResult::held){drain(*now);return false;}
        if(ticket_!=t)return false;
        if(!request_||candidate_.size!=staging_.size||!digest_matches(candidate_,request_->image.digest)){drain(*now);return false;}
        if(configured_.complete(t,true,now)!=LeaseResult::released){discard();phase_=SimUpdatePhase::unknown;return false;}
        auto s=configured_.status_port().current(now);
        if(s.phase!=MaintenancePhase::lease_released){discard();phase_=s.phase==MaintenancePhase::drained_released?SimUpdatePhase::aborted:SimUpdatePhase::unknown;return false;}
        selection_=SelectionEvidence{t,request_->image,*now};
        if(configured_.observe(now).phase!=MaintenancePhase::selected){discard();phase_=SimUpdatePhase::unknown;return false;}
        staging_={};phase_=SimUpdatePhase::selected;return true;
    }
    [[nodiscard]] bool boot_candidate(Tick deadline,std::optional<Tick> now) noexcept {
        if(!clock(now)||phase_!=SimUpdatePhase::selected||!request_||deadline<=*now)return false;
        if(!config_.compatible(*request_,now)||!digest_matches(candidate_,request_->image.digest)){
            phase_=SimUpdatePhase::unknown;return false;
        }
        ++boot_.running.generation;boot_.running.slot=request_->image.target;boot_.running.digest=request_->image.digest;
        boot_.validation=BootValidation::pending;boot_deadline_=deadline;
        if(configured_.observe(now).phase!=MaintenancePhase::running_pending){phase_=SimUpdatePhase::unknown;return false;}
        phase_=SimUpdatePhase::pending;return true;
    }
    [[nodiscard]] bool assess(SimBootVerdict verdict,std::optional<Tick> now) noexcept {
        if(!clock(now)||phase_!=SimUpdatePhase::pending||!request_)return false;
        if(*now>=boot_deadline_||verdict==SimBootVerdict::failed)return rollback(*now);
        if(!config_.compatible(*request_,now)||!digest_matches(candidate_,request_->image.digest))return rollback(*now);
        if(verdict!=SimBootVerdict::healthy)return false;
        boot_.validation=BootValidation::confirmed;
        if(configured_.observe(now).phase!=MaintenancePhase::confirmed){phase_=SimUpdatePhase::unknown;return false;}
        phase_=SimUpdatePhase::confirmed;return true;
    }
    [[nodiscard]] MaintenanceStatus status(std::optional<Tick> now) noexcept {
        if(phase_==SimUpdatePhase::unknown)return {MaintenancePhase::unknown,{},{},now,{}};
        return configured_.status_port().current(now);
    }
};
}
