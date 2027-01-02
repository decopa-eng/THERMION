#include "thm/wifi_setup_owner.hpp"
#include <limits>
namespace thm::candidate {
using R=WifiSetupResult;
R WifiSetupOwner::abort() noexcept {
    if(!active_)return terminal_?R::unknown:R::refused;
    bool clean=backend_.abort(backend_.context,*active_);
    auto restored=backend_.read(backend_.context);
    active_.reset();
    if(!clean||restored!=previous_)terminal_=true;
    previous_.reset();return terminal_?R::unknown:R::canceled;
}
bool WifiSetupOwner::network_lost() const noexcept {
    return static_cast<bool>(loss_.context)!=static_cast<bool>(loss_.retired)||
        (loss_.context&&loss_.retired(loss_.context));
}
bool WifiSetupOwner::clock(std::optional<NetworkTick> now) noexcept {
    if(terminal_)return false;
    if(!now||(last_now_&&*now<*last_now_)){(void)abort();committed_identity_.reset();terminal_=true;return false;}
    last_now_=now;return true;
}
bool WifiSetupOwner::approved(WifiSetupAction action,WifiSetupRequest const& r,NetworkTick now) noexcept {
    return approval_.context&&approval_.check&&approval_.check(approval_.context,action,r,now);
}
bool WifiSetupOwner::matches(WifiTrialEvidence const& trial,std::optional<NetworkStatus> const& live,NetworkTick now) const noexcept {
    return active_&&trial.request==*active_&&trial.network.link>prior_link_&&
        trial.observed_at>=started_at_&&trial.observed_at<=now&&
        now-trial.observed_at<=trial_age_&&
        addressed_identity(live,now)==trial.network&&live&&live->observed_at==trial.observed_at;
}
R WifiSetupOwner::start(WifiSetupRequest const& r,std::optional<NetworkTick> now) noexcept {
    if(!clock(now))return R::unknown;
    if(active_||!ttl_||trial_age_>ttl_||!r.sequence||r.sequence<=sequence_||!r.profile||r.expiry<=*now||r.expiry-*now>ttl_||
       !backend_.context||!backend_.read||!backend_.stage||!backend_.trial||!backend_.commit||!backend_.abort||
       !approved(WifiSetupAction::start,r,*now))return R::refused;
    auto old=backend_.read(backend_.context);
    if(!old||!old->generation||old->generation!=r.expected_generation||(r.restore_existing?old->profile!=r.profile:old->profile==r.profile||old->generation==std::numeric_limits<std::uint64_t>::max()))return R::refused;
    if(watermark_&&(old->generation<watermark_->generation||(old->generation==watermark_->generation&&old!=watermark_))){committed_identity_.reset();terminal_=true;return R::unknown;}
    auto live=network_.current(now);
    if(network_lost())return R::refused;
    if(live&&(live->evaluated_at!=*now||live->observed_at>*now||!live->identity.link))return R::refused;
    prior_link_=live?live->identity.link:0;
    watermark_=previous_=old;sequence_=r.sequence;active_=r;started_at_=*now;
    committed_identity_.reset();
    if(!backend_.stage(backend_.context,r)||backend_.read(backend_.context)!=previous_)return abort();
    return R::testing;
}
R WifiSetupOwner::poll(std::optional<NetworkTick> now) noexcept {
    if(!clock(now))return R::unknown;
    if(!active_)return R::refused;
    if(*now>=active_->expiry||backend_.read(backend_.context)!=previous_)return abort();
    // A pending/absent association is normal. Only an explicit sticky
    // terminal witness consumes the attempt early, via the existing abort.
    if(loss_.retired){(void)network_.current(now);if(network_lost())return abort();}
    return R::testing;
}
R WifiSetupOwner::confirm(std::uint64_t sequence,std::optional<NetworkTick> now,WifiSetupConfirmClock fresh) noexcept {
    auto state=poll(now);if(state!=R::testing)return state;
    if(active_->sequence!=sequence||!approved(WifiSetupAction::commit,*active_,*now))return R::refused;
    auto resample=[&]() noexcept {
        if(!fresh.read||!trial_age_)return true;
        const auto sampled=fresh.read(fresh.context);
        if(!sampled||*sampled<*now||*sampled>=active_->expiry)return false;
        now=sampled;last_now_=sampled;return true;
    };
    auto failed_clock=[&]() noexcept {
        (void)abort();terminal_=true;committed_identity_.reset();return R::unknown;
    };
    if(!resample())return failed_clock();
    // Drain the shared event owner at the exact caller tick before asking
    // for the historical trial receipt. The receipt must never advance
    // that owner's clock or invent a new observation time.
    auto live=network_.current(now);
    auto trial=backend_.trial(backend_.context);
    if(!resample())return failed_clock();
    live=network_.current(now);
    if(network_lost())return abort();
    if(!trial||!matches(*trial,live,*now))return R::refused;
    if(backend_.read(backend_.context)!=previous_)return abort();
    if(!resample())return failed_clock();
    // The storage read and local approval are callbacks: do not commit on
    // an earlier network observation if either changes the live connection.
    if(!approved(WifiSetupAction::commit,*active_,*now))return R::refused;
    // Approval may also invalidate the backend's trial evidence without
    // changing the network identity. Re-read both before the write.
    const auto final_trial=backend_.trial(backend_.context);
    if(!resample())return failed_clock();
    live=network_.current(now);
    if(network_lost())return abort();
    if(!final_trial||final_trial->network!=trial->network||
       final_trial->observed_at!=trial->observed_at||!matches(*final_trial,live,*now))return R::refused;
    const WifiProfileRecord next=active_->restore_existing?*previous_:WifiProfileRecord{previous_->generation+1,active_->profile};
    bool committed=backend_.commit(backend_.context,*active_,*previous_,next);
    auto stored=backend_.read(backend_.context);
    if(!committed||stored!=next){(void)abort();terminal_=true;return R::unknown;}
    watermark_=next;
    // A confirmed durable profile is not proof that its tested association
    // survived the commit and subsequent storage readback. Do not undo a
    // known committed record or retry automatically on lost network proof.
    // The durable commit/readback can consume the remaining budget or
    // race with a new link. Check the original receipt at a fresh tick,
    // never publish a new lease based on the pre-write observation.
    const bool timely=resample();
    live=timely?network_.current(now):std::nullopt;
    const bool retained=timely&&!network_lost()&&matches(*trial,live,*now);
    active_.reset();previous_.reset();
    if(!retained){terminal_=true;return R::unknown;}
    committed_identity_=trial->network;
    return R::committed;
}
R WifiSetupOwner::cancel(std::uint64_t sequence,std::optional<NetworkTick> now) noexcept {
    if(!clock(now))return R::unknown;
    if(!active_||active_->sequence!=sequence)return R::refused;
    return abort();
}
WifiSetupPort WifiSetupOwner::port() & noexcept {
    return {this,
        [](void* p,WifiSetupRequest const& r,std::optional<NetworkTick> n) noexcept{return static_cast<WifiSetupOwner*>(p)->start(r,n);},
        [](void* p,std::uint64_t s,std::optional<NetworkTick> n) noexcept{return static_cast<WifiSetupOwner*>(p)->confirm(s,n);},
        [](void* p,std::uint64_t s,std::optional<NetworkTick> n) noexcept{return static_cast<WifiSetupOwner*>(p)->cancel(s,n);},
        [](void* p,std::optional<NetworkTick> n) noexcept{return static_cast<WifiSetupOwner*>(p)->poll(n);}};
}
}
