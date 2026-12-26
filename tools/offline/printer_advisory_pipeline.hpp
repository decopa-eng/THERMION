#pragma once
#include "bounded_session_payload.hpp"
#include "printer_advisory_schema.hpp"

namespace thm::offline {
enum class PipelineIngest : std::uint8_t { unavailable, schema_refused, observation_refused, observation_accepted };
// Offline composition of existing witnesses. Only this owner drives both
// session lifecycles. A transport operation ID is also the normalized
// observation sequence in this synthetic schema. No real network or authority.
template<std::size_t Capacity>
class PrinterAdvisoryPipeline final {
    BoundedSessionPayload<Capacity> transport_;
    PrinterAdvisoryModel advisory_;
    PrinterSource const source_;
    std::optional<PrinterSession> current_{};
    std::optional<Tick> last_time_{};
    Tick expiry_{};
    std::uint64_t link_{};
    bool terminal_{};
    constexpr void retire(Tick now) noexcept {
        if(current_){
            auto id=*current_;
            (void)transport_.end(id.link,id.session,now);
            (void)advisory_.end(id,now);
        }
        current_.reset();expiry_=0;
    }
    constexpr bool observe(std::optional<Tick> now) noexcept {
        if(terminal_)return false;
        if(!now||(last_time_&&*now<*last_time_)){
            // The wrapper may have observed a newer tick than either owner.
            // Explicitly poison both clocks, rather than assuming that the
            // regressed tick is also a regression for each child.
            (void)transport_.link(link_,false,std::nullopt);
            (void)advisory_.view(std::nullopt);
            current_.reset();expiry_=0;terminal_=true;return false;
        }
        last_time_=now;
        if(current_&&*now>=expiry_)retire(*now);
        return true;
    }
public:
    explicit constexpr PrinterAdvisoryPipeline(Lane lane,AdvisoryConfig config) noexcept
        :transport_(lane),advisory_(config),source_(config.source),
         terminal_(advisory_.terminal()||(lane!=Lane::http&&lane!=Lane::mqtt&&lane!=Lane::websocket)){}
    PrinterAdvisoryPipeline(PrinterAdvisoryPipeline const&)=delete;
    PrinterAdvisoryPipeline& operator=(PrinterAdvisoryPipeline const&)=delete;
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
        return advisory_.update(*patch,now)==AdvisoryResult::accepted?
            I::observation_accepted:I::observation_refused;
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
    [[nodiscard]] constexpr PrinterAdvisory view(std::optional<Tick> now) noexcept {
        if(!observe(now)||!current_)return {};
        return advisory_.view(now);
    }
};
}
