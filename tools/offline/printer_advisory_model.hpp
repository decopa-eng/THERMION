#pragma once
#include <cstdint>
#include <optional>

namespace thm::offline {
using AdvisoryTick=std::uint64_t;
enum class PrinterProvider : std::uint8_t { bambu, klipper, snapmaker, prusa };
enum class PrinterActivity : std::uint8_t { idle, printing, paused, fault };
enum class AdvisoryResult : std::uint8_t { refused, accepted, retired };
struct PrinterSource {
    PrinterProvider provider{};
    std::uint64_t model{},firmware{};
    constexpr bool operator==(PrinterSource const&) const noexcept=default;
};
struct PrinterSession {
    PrinterSource source{};
    std::uint64_t link{},session{};
    constexpr bool operator==(PrinterSession const&) const noexcept=default;
};
struct AdvisoryConfig {
    PrinterSource source{};
    bool activity_supported{},progress_supported{},chamber_supported{};
    AdvisoryTick maximum_age{};
    std::int32_t minimum_chamber_milli_c{},maximum_chamber_milli_c{};
};
template<class T> struct AdvisoryField {
    AdvisoryTick observed_at{};
    std::optional<T> value{}; // explicit unknown, not zero
};
template<class T> using AdvisoryPatch=std::optional<AdvisoryField<T>>; // omitted != unknown
struct PrinterPatch {
    PrinterSession identity{};
    std::uint64_t sequence{};
    AdvisoryPatch<PrinterActivity> activity{};
    AdvisoryPatch<std::uint16_t> progress_permille{};
    AdvisoryPatch<std::int32_t> chamber_milli_c{};
};
struct PrinterAdvisory {
    std::optional<PrinterSession> identity{};
    std::optional<AdvisoryTick> evaluated_at{};
    AdvisoryPatch<PrinterActivity> activity{};
    AdvisoryPatch<std::uint16_t> progress_permille{};
    AdvisoryPatch<std::int32_t> chamber_milli_c{};
};
// Tools-only typed observation model. No provider discovery, authentication,
// wire decoding, command creation or local safety input. IDs and ranges are
// fixture-supplied, not verified printer capabilities.
class PrinterAdvisoryModel final {
    AdvisoryConfig const config_;
    std::optional<PrinterSession> session_{};
    std::optional<AdvisoryTick> last_time_{};
    AdvisoryTick started_{};
    std::uint64_t last_link_{},last_session_{},last_sequence_{};
    bool terminal_{};
    PrinterAdvisory stored_{};
    [[nodiscard]] static constexpr bool valid_source(PrinterSource s) noexcept {
        switch(s.provider){
        case PrinterProvider::bambu:case PrinterProvider::klipper:
        case PrinterProvider::snapmaker:case PrinterProvider::prusa:break;
        default:return false;
        }
        return s.model&&s.firmware;
    }
    [[nodiscard]] static constexpr bool valid_activity(PrinterActivity a) noexcept {
        switch(a){
        case PrinterActivity::idle:case PrinterActivity::printing:
        case PrinterActivity::paused:case PrinterActivity::fault:return true;
        default:return false;
        }
    }
    constexpr void retire() noexcept {
        session_.reset();stored_={};last_sequence_=0;started_=0;
    }
    constexpr bool observe(std::optional<AdvisoryTick> now) noexcept {
        if(terminal_)return false;
        if(!now||(last_time_&&*now<*last_time_)){
            terminal_=true;retire();return false;
        }
        last_time_=now;return true;
    }
    template<class T> [[nodiscard]] constexpr bool valid_field(AdvisoryPatch<T> const& patch,
            AdvisoryPatch<T> const& previous,bool supported,AdvisoryTick now) const noexcept {
        if(!patch)return true;
        if(!supported||patch->observed_at<started_||patch->observed_at>now||
           now-patch->observed_at>config_.maximum_age)return false;
        return !previous||patch->observed_at>=previous->observed_at;
    }
    template<class T> [[nodiscard]] constexpr AdvisoryPatch<T> fresh(AdvisoryPatch<T> const& p,
            AdvisoryTick now) const noexcept {
        return p&&p->observed_at<=now&&now-p->observed_at<=config_.maximum_age?p:std::nullopt;
    }
public:
    explicit constexpr PrinterAdvisoryModel(AdvisoryConfig config) noexcept:config_(config){
        terminal_=!valid_source(config.source)||!config.maximum_age||
            !(config.activity_supported||config.progress_supported||config.chamber_supported)||
            (config.chamber_supported&&config.minimum_chamber_milli_c>config.maximum_chamber_milli_c);
    }
    PrinterAdvisoryModel(PrinterAdvisoryModel const&)=delete;
    PrinterAdvisoryModel& operator=(PrinterAdvisoryModel const&)=delete;
    [[nodiscard]] constexpr bool terminal() const noexcept{return terminal_;}
    // An explicit new session retires every previous observation. No session
    // ID reuse, even across link changes. No implicit reconnect.
    [[nodiscard]] constexpr AdvisoryResult begin(PrinterSession id,std::optional<AdvisoryTick> now) noexcept {
        if(!observe(now)||id.source!=config_.source||!id.link||id.link<last_link_||
           !id.session||id.session<=last_session_)return AdvisoryResult::refused;
        retire();session_=id;started_=*now;last_link_=id.link;last_session_=id.session;
        return AdvisoryResult::accepted;
    }
    [[nodiscard]] constexpr AdvisoryResult end(PrinterSession id,std::optional<AdvisoryTick> now) noexcept {
        if(!observe(now)||!session_||*session_!=id)return AdvisoryResult::refused;
        retire();return AdvisoryResult::retired;
    }
    // Transactional patch: malformed, unsupported or stale fields reject the
    // whole patch. Equal field ticks may be superseded by a strictly newer
    // message sequence. Omitted fields retain their original timestamps.
    [[nodiscard]] constexpr AdvisoryResult update(PrinterPatch const& p,std::optional<AdvisoryTick> now) noexcept {
        if(!observe(now)||!session_||p.identity!=*session_||!p.sequence||p.sequence<=last_sequence_||
           !(p.activity||p.progress_permille||p.chamber_milli_c))return AdvisoryResult::refused;
        if(!valid_field(p.activity,stored_.activity,config_.activity_supported,*now)||
           !valid_field(p.progress_permille,stored_.progress_permille,config_.progress_supported,*now)||
           !valid_field(p.chamber_milli_c,stored_.chamber_milli_c,config_.chamber_supported,*now))
            return AdvisoryResult::refused;
        if(p.activity&&p.activity->value&&!valid_activity(*p.activity->value))return AdvisoryResult::refused;
        if(p.progress_permille&&p.progress_permille->value&&*p.progress_permille->value>1000)
            return AdvisoryResult::refused;
        if(p.chamber_milli_c&&p.chamber_milli_c->value&&
           (*p.chamber_milli_c->value<config_.minimum_chamber_milli_c||
            *p.chamber_milli_c->value>config_.maximum_chamber_milli_c))return AdvisoryResult::refused;
        last_sequence_=p.sequence;
        if(p.activity)stored_.activity=p.activity;
        if(p.progress_permille)stored_.progress_permille=p.progress_permille;
        if(p.chamber_milli_c)stored_.chamber_milli_c=p.chamber_milli_c;
        return AdvisoryResult::accepted;
    }
    [[nodiscard]] constexpr PrinterAdvisory view(std::optional<AdvisoryTick> now) noexcept {
        if(!observe(now)||!session_)return {};
        return {session_,now,fresh(stored_.activity,*now),fresh(stored_.progress_permille,*now),
            fresh(stored_.chamber_milli_c,*now)};
    }
};
}
