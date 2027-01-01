#pragma once
#include "selected_status.hpp"
#include "thm/validated_config_contracts.hpp"

namespace thm::qualification {
// The selected product's software presentation. These pages and the two
// existing synthetic preference fields have no actuator or device authority.
// The selected runtime has no preference provider or physical input.
enum class SelectedLocalPage : std::uint8_t { overview, identity, diagnostics, settings };
struct SelectedLocalPreferencesPort {
    void* context{};
    ConfigOutcome (*reload)(void*) noexcept{};
    ConfigOutcome (*update)(void*,ConfigUpdate const&) noexcept{};
    [[nodiscard]] constexpr bool available() const noexcept {
        return context&&reload&&update;
    }
};
struct SelectedLocalScreen {
    char const* page{};
    char const* first{};
    char const* second{};
    char const* third{};
    char const* fourth{};
};
[[nodiscard]] constexpr char const* local_thermal_field(SelectedStatus state) noexcept {
    switch(state){
    case SelectedStatus::mock_denial_observed:return "thermal=mock_denial_observed";
    case SelectedStatus::unavailable:return "thermal=unavailable";
    case SelectedStatus::stale:return "thermal=stale";
    default:return nullptr;
    }
}
[[nodiscard]] constexpr char const* local_preference_field(ConfigStatus s) noexcept {
    switch(s){
    case ConfigStatus::loaded:return "preferences=loaded";
    case ConfigStatus::committed:return "preferences=committed";
    case ConfigStatus::unchanged:return "preferences=unchanged";
    case ConfigStatus::not_committed:return "preferences=not_committed";
    case ConfigStatus::uncertain:return "preferences=uncertain";
    case ConfigStatus::invalid_record:return "preferences=invalid_record";
    case ConfigStatus::unauthorized:return "preferences=unauthorized";
    case ConfigStatus::stale_generation:return "preferences=stale_generation";
    case ConfigStatus::invalid_preferences:return "preferences=invalid_preferences";
    case ConfigStatus::exhausted:return "preferences=exhausted";
    default:return "preferences=unavailable";
    }
}
class SelectedLocalPanel final {
    SelectedLocalPreferencesPort port_{};
    SelectedLocalPage page_{SelectedLocalPage::overview};
    ConfigStatus feedback_{ConfigStatus::unavailable};
    // Last explicitly confirmed synthetic record, never a live storage lease.
    std::optional<MockConfigRecord> confirmed_{};
    [[nodiscard]] ConfigStatus reject(ConfigStatus status) noexcept {
        confirmed_.reset();feedback_=status;return status;
    }
public:
    explicit constexpr SelectedLocalPanel(SelectedLocalPreferencesPort port={}) noexcept:port_(port){}
    SelectedLocalPanel(SelectedLocalPanel const&)=delete;
    SelectedLocalPanel& operator=(SelectedLocalPanel const&)=delete;
    [[nodiscard]] SelectedLocalPage page() const noexcept{return page_;}
    [[nodiscard]] bool open(SelectedLocalPage page) noexcept {
        switch(page){
        case SelectedLocalPage::overview:case SelectedLocalPage::identity:
        case SelectedLocalPage::diagnostics:case SelectedLocalPage::settings:
            // Leaving settings discards the edit generation. Re-entering
            // never resumes an old write or implies current persistence.
            if(page!=page_){confirmed_.reset();feedback_=ConfigStatus::unavailable;}
            page_=page;return true;
        default:return false;
        }
    }
    [[nodiscard]] bool next() noexcept {
        switch(page_){
        case SelectedLocalPage::overview:return open(SelectedLocalPage::identity);
        case SelectedLocalPage::identity:return open(SelectedLocalPage::diagnostics);
        case SelectedLocalPage::diagnostics:return open(SelectedLocalPage::settings);
        default:return false;
        }
    }
    [[nodiscard]] bool previous() noexcept {
        switch(page_){
        case SelectedLocalPage::settings:return open(SelectedLocalPage::diagnostics);
        case SelectedLocalPage::diagnostics:return open(SelectedLocalPage::identity);
        case SelectedLocalPage::identity:return open(SelectedLocalPage::overview);
        default:return false;
        }
    }
    [[nodiscard]] std::optional<MockConfigRecord> confirmed() const noexcept{return confirmed_;}
    [[nodiscard]] ConfigStatus refresh() noexcept {
        if(page_!=SelectedLocalPage::settings||!port_.available())
            return reject(ConfigStatus::unavailable);
        const auto r=port_.reload(port_.context);
        if(r.status==ConfigStatus::loaded&&!r.accepted&&!r.persistence_requested&&
           r.confirmed&&valid_mock_config_record(*r.confirmed)){
            confirmed_=r.confirmed;feedback_=r.status;return feedback_;
        }
        if(!r.confirmed&&!r.accepted&&!r.persistence_requested&&
           (r.status==ConfigStatus::unavailable||r.status==ConfigStatus::invalid_record))
            return reject(r.status);
        return reject(ConfigStatus::invalid_record);
    }
    // Only the existing passive display preference pair is accepted. A
    // synthetic owner must supply explicit approval and the displayed
    // generation. No implicit retries, reprovisioning, or cached success.
    [[nodiscard]] ConfigStatus save(ConfigUpdate const& request) noexcept {
        if(page_!=SelectedLocalPage::settings||!request.authorized)
            return reject(ConfigStatus::unauthorized);
        if(!port_.available()||!confirmed_)return reject(ConfigStatus::unavailable);
        const auto prior=*confirmed_;
        if(request.expected_generation!=prior.generation)
            return reject(ConfigStatus::stale_generation);
        if(request.preferences.detail_level>3||
           (!request.preferences.display_enabled&&request.preferences.detail_level!=0))
            return reject(ConfigStatus::invalid_preferences);
        const auto r=port_.update(port_.context,request);
        const bool same=request.preferences==prior.preferences;
        const bool can_increment=prior.generation!=UINT64_MAX;
        // Validate outcome-specific confirmed record before exposing it.
        if(r.confirmed&&valid_mock_config_record(*r.confirmed)&&r.accepted){
            if(same&&r.status==ConfigStatus::unchanged&&!r.persistence_requested&&*r.confirmed==prior){
                feedback_=r.status;confirmed_=r.confirmed;return feedback_;
            }
            if(!same&&can_increment&&r.persistence_requested&&
               ((r.status==ConfigStatus::committed&&
                 *r.confirmed==MockConfigRecord{mock_config_schema,prior.generation+1,request.preferences})||
                (r.status==ConfigStatus::not_committed&&*r.confirmed==prior))){
                feedback_=r.status;confirmed_=r.confirmed;return feedback_;
            }
        }
        if(r.status==ConfigStatus::uncertain||r.persistence_requested||r.accepted)
            return reject(ConfigStatus::uncertain);
        switch(r.status){
        case ConfigStatus::unavailable:case ConfigStatus::unauthorized:
        case ConfigStatus::stale_generation:case ConfigStatus::invalid_preferences:
        case ConfigStatus::invalid_record:case ConfigStatus::exhausted:return reject(r.status);
        default:return reject(ConfigStatus::invalid_record);
        }
    }
    [[nodiscard]] SelectedLocalScreen screen(SelectedStatus status) const noexcept {
        const auto thermal=local_thermal_field(status);
        if(!thermal)return {}; // no stale fields for invalid owner/provider
        switch(page_){
        case SelectedLocalPage::overview:
            return {"overview",thermal,"sensor=unavailable","wifi=unconfigured","physical=not_verified"};
        case SelectedLocalPage::identity:
            return {"identity","product=THERMION","device=unknown","firmware=unknown","board=unqualified"};
        case SelectedLocalPage::diagnostics:
            return {"diagnostics",thermal,"temperature=unavailable","outputs=unobserved","transport=unavailable"};
        case SelectedLocalPage::settings:{
            const char* display="display_preference=unknown";
            const char* detail="detail=unknown";
            if(confirmed_){
                display=confirmed_->preferences.display_enabled?"display_preference=enabled_mock":"display_preference=disabled_mock";
                constexpr char const* levels[]{"detail=0","detail=1","detail=2","detail=3"};
                detail=levels[confirmed_->preferences.detail_level];
            }
            const char* persistence=feedback_==ConfigStatus::committed?"persistence=confirmed_mock":
                feedback_==ConfigStatus::not_committed?"persistence=not_committed":
                feedback_==ConfigStatus::uncertain?"persistence=uncertain":"persistence=not_requested";
            return {"settings",local_preference_field(feedback_),display,detail,persistence};
        }
        default:return {};
        }
    }
};
}
