#include "thm/preference_api_owner.hpp"
namespace thm::candidate {
PreferenceReply PreferenceApiOwner::execute(PreferenceOrigin origin,PreferenceRequest r,std::optional<NetworkTick> now) noexcept {
    using R=PreferenceResult;
    if(busy_||terminal_)return {};
    busy_=true;struct Reset {bool& busy;~Reset(){busy=false;}} reset{busy_};
    if(!now||(last_now_&&*now<*last_now_)){terminal_=true;return {};}
    last_now_=now;
    auto& sequence=sequences_[origin==PreferenceOrigin::api?0U:1U];
    if(!ttl_||!r.sequence||r.sequence<=sequence||r.expiry<=*now||r.expiry-*now>ttl_||!approval_.context||!approval_.check)return {};
    bool const reading=r.operation==PreferenceOperation::read;
    if(reading){if(r.expected_generation||r.preference!=DisplayPreference{})return {};}
    else if(r.operation!=PreferenceOperation::write||!r.expected_generation||r.preference.detail>3||(!r.preference.enabled&&r.preference.detail))return {};
    auto prior=config_.view();
    if(!prior||(!reading&&prior->generation!=r.expected_generation))return {};
    if(!approval_.check(approval_.context,origin,r,*now)||config_.view()!=prior)return {};
    sequence=r.sequence;
    auto pref=reading?prior->preferences:thm::MockPreferences{r.preference.enabled,r.preference.detail};
    auto outcome=config_.update({prior->generation,pref,true});
    // A revoked grant after a storage callback cannot undo a committed write.
    // Redact the result; do not report a refusal or retry the write.
    if(!approval_.check(approval_.context,origin,r,*now))return {R::redacted,{}};
    if(outcome.status==thm::ConfigStatus::uncertain)return {R::unknown,{}};
    if(!outcome.accepted||!outcome.confirmed||config_.view()!=outcome.confirmed)return {};
    auto const& record=*outcome.confirmed;
    PreferenceSnapshot snapshot{record.generation,{record.preferences.display_enabled,record.preferences.detail_level}};
    switch(outcome.status){
    case thm::ConfigStatus::unchanged:return {reading?R::observed:R::unchanged,snapshot};
    case thm::ConfigStatus::committed:return {R::committed,snapshot};
    case thm::ConfigStatus::not_committed:return {R::not_committed,snapshot};
    default:return {};
    }
}
PreferencePort PreferenceApiOwner::api_port() & noexcept {
    return {this,[](void* p,PreferenceRequest const& r,std::optional<NetworkTick> now) noexcept{return static_cast<PreferenceApiOwner*>(p)->execute(PreferenceOrigin::api,r,now);}};
}
PreferencePort PreferenceApiOwner::provisioning_port() & noexcept {
    return {this,[](void* p,PreferenceRequest const& r,std::optional<NetworkTick> now) noexcept{return static_cast<PreferenceApiOwner*>(p)->execute(PreferenceOrigin::provisioning,r,now);}};
}
}
