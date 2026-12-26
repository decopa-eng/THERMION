#pragma once
#include <type_traits>
#include "printer_advisory_pipeline.hpp"
#include "printer_advisory_consumer.hpp"

namespace thm::offline {
struct FieldRevisions {
    std::uint64_t activity{},progress{},chamber{};
};
struct VersionedAdvisory {
    PrinterAdvisory observation{};
    FieldRevisions revisions{};
};
// Revision witness for accepted normalized patches within one owner lifetime.
// Equality of a revision is not cryptographic provenance or reboot identity.
// Offline composition of existing witnesses. Only this owner drives both
// session lifecycles. A transport operation ID is also the normalized
// observation sequence in this synthetic schema. No real network or authority.
template<std::size_t Capacity>
class VersionedPrinterAdvisoryPipeline final {
    BoundedSessionPayload<Capacity> transport_;
    PrinterAdvisoryModel advisory_;
    PrinterSource const source_;
    std::optional<PrinterSession> current_{};
    std::optional<Tick> last_time_{};
    Tick expiry_{};
    std::uint64_t link_{};
    bool terminal_{};
    FieldRevisions revisions_{};
    constexpr void retire(Tick now) noexcept {
        if(current_){
            auto id=*current_;
            (void)transport_.end(id.link,id.session,now);
            (void)advisory_.end(id,now);
        }
        current_.reset();expiry_=0;revisions_={};
    }
    constexpr bool observe(std::optional<Tick> now) noexcept {
        if(terminal_)return false;
        if(!now||(last_time_&&*now<*last_time_)){
            // The wrapper may have observed a newer tick than either owner.
            // Explicitly poison both clocks, rather than assuming that the
            // regressed tick is also a regression for each child.
            (void)transport_.link(link_,false,std::nullopt);
            (void)advisory_.view(std::nullopt);
            current_.reset();expiry_=0;revisions_={};terminal_=true;return false;
        }
        last_time_=now;
        if(current_&&*now>=expiry_)retire(*now);
        return true;
    }
public:
    explicit constexpr VersionedPrinterAdvisoryPipeline(Lane lane,AdvisoryConfig config) noexcept
        :transport_(lane),advisory_(config),source_(config.source),
         terminal_(advisory_.terminal()||(lane!=Lane::http&&lane!=Lane::mqtt&&lane!=Lane::websocket)){}
    VersionedPrinterAdvisoryPipeline(VersionedPrinterAdvisoryPipeline const&)=delete;
    VersionedPrinterAdvisoryPipeline& operator=(VersionedPrinterAdvisoryPipeline const&)=delete;
    [[nodiscard]] constexpr bool terminal() const noexcept{return terminal_;}
    [[nodiscard]] constexpr Result link(std::uint64_t generation,bool connected,std::optional<Tick> now) noexcept {
        if(!observe(now))return Result::refused;
        auto result=transport_.link(generation,connected,now);
        if(result==Result::accepted){
            if(generation!=link_||!connected)retire(*now);
            link_=generation;
        }
        return result;
    }
    [[nodiscard]] constexpr Result begin(PrinterSession id,Tick expiry,std::optional<Tick> now) noexcept {
        if(!observe(now)||current_||id.source!=source_)return Result::refused;
        if(transport_.begin(id.link,id.session,expiry,now)!=Result::accepted)return Result::refused;
        if(advisory_.begin(id,now)!=AdvisoryResult::accepted){
            // Unexpected disagreement: do not allow another session in this
            // instance even if one underlying owner could continue.
            (void)transport_.end(id.link,id.session,now);
            terminal_=true;return Result::refused;
        }
        current_=id;expiry_=expiry;return Result::accepted;
    }
    [[nodiscard]] constexpr Result start(Token token,std::size_t size,Tick expiry,std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_)return Result::refused;
        return transport_.start(token,size,expiry,now);
    }
    [[nodiscard]] constexpr Result fragment(Token token,std::size_t offset,std::span<std::uint8_t const> bytes,
                                              bool final,std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_)return Result::refused;
        return transport_.fragment(token,offset,bytes,final,now);
    }
    [[nodiscard]] PipelineIngest ingest(Token token,std::optional<Tick> now) noexcept {
        using I=PipelineIngest;
        if(!observe(now)||!current_)return I::unavailable;
        auto payload=transport_.take(token,now);
        if(!payload)return I::unavailable;
        if(payload->identity!=token||token.link!=current_->link||token.session!=current_->session||
           !payload->size||payload->size>payload->bytes.size())return I::schema_refused;
        auto const bytes=std::string_view(reinterpret_cast<char const*>(payload->bytes.data()),payload->size);
        auto const patch=PrinterAdvisorySchema::decode(bytes,*current_);
        if(!patch||patch->sequence!=token.operation)return I::schema_refused;
        if(advisory_.update(*patch,now)!=AdvisoryResult::accepted)return I::observation_refused;
        // Update stamps only after atomic acceptance, including equal values
        // and explicit unknown. Omitted fields retain their own stamps.
        if(patch->activity)revisions_.activity=patch->sequence;
        if(patch->progress_permille)revisions_.progress=patch->sequence;
        if(patch->chamber_milli_c)revisions_.chamber=patch->sequence;
        return I::observation_accepted;
    }
    // Notification outcome supplied by the fixture, not generated from
    // ingest success. Neither outcome rolls back or repeats an observation.
    [[nodiscard]] constexpr Result notify(Token token,bool ok,std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_)return Result::refused;
        return transport_.notify(token,ok,now);
    }
    [[nodiscard]] constexpr Result cancel(Token token,std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_)return Result::refused;
        return transport_.cancel(token,now);
    }
    [[nodiscard]] constexpr Result end(PrinterSession id,std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_||*current_!=id)return Result::refused;
        retire(*now);return Result::retired;
    }
    // No retained output copy can bypass this live session lease check.
    [[nodiscard]] constexpr VersionedAdvisory view(std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_)return {};
        auto observation=advisory_.view(now);
        return {observation,{observation.activity?revisions_.activity:0,
            observation.progress_permille?revisions_.progress:0,
            observation.chamber_milli_c?revisions_.chamber:0}};
    }
};

template<std::size_t Capacity>
[[nodiscard]] constexpr VersionedAdvisory recheck_versioned_advisory(
    VersionedPrinterAdvisoryPipeline<Capacity>& owner,VersionedAdvisory const& cached,
    PrinterSession expected,std::optional<Tick> now,Tick maximum_age) noexcept {
    auto const live=owner.view(now);
    auto const& old=cached.observation;auto const& current=live.observation;
    if(!now||!maximum_age||old.identity!=expected||!old.evaluated_at||
       *old.evaluated_at>*now||current.identity!=expected||current.evaluated_at!=now)return {};
    using advisory_consumer_detail::confirmed_field;
    auto check=[&](auto const& a,auto const& b,std::uint64_t prior,std::uint64_t latest){
        using Field=std::remove_cvref_t<decltype(a)>;
        if(!prior||prior!=latest)return Field{};
        return confirmed_field(a,b,*old.evaluated_at,*now,maximum_age);
    };
    PrinterAdvisory result{expected,now,
        check(old.activity,current.activity,cached.revisions.activity,live.revisions.activity),
        check(old.progress_permille,current.progress_permille,cached.revisions.progress,live.revisions.progress),
        check(old.chamber_milli_c,current.chamber_milli_c,cached.revisions.chamber,live.revisions.chamber)};
    return {result,{result.activity?live.revisions.activity:0,
        result.progress_permille?live.revisions.progress:0,
        result.chamber_milli_c?live.revisions.chamber:0}};
}
}
