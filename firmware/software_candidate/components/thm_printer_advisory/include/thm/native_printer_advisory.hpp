#pragma once
#include "thm/network_session_owner.hpp"
#include "thm/http_response_reader.hpp"
#include "thm/protocol_messages.hpp"
#include "printer_advisory_schema.hpp"
#include "thm/native_advisory_contract.hpp"
namespace thm::candidate {
enum class AdvisoryIngest : std::uint8_t { refused, accepted };
constexpr SessionConsumer consumer(pa::PrinterProvider p) noexcept {
    switch(p){
    case pa::PrinterProvider::bambu:return SessionConsumer::bambu;
    case pa::PrinterProvider::klipper:return SessionConsumer::klipper;
    case pa::PrinterProvider::snapmaker:return SessionConsumer::snapmaker;
    case pa::PrinterProvider::prusa:return SessionConsumer::prusa;
    }
    return static_cast<SessionConsumer>(255);
}
// Native normalized fixture bridge, not a vendor wire dialect. Only this
// serialized owner drives its session; no local mode or output authority.
template<pa::PrinterProvider Provider,TransportLane Lane>
requires (supports(consumer(Provider),Lane))
class NativePrinterAdvisory final {
    NetworkStatusPort network_;
    NetworkSessionOwner<Lane> transport_;
    pa::AdvisoryConfig const config_;
    pa::PrinterAdvisoryModel model_;
    std::optional<NetworkTick> last_now_{};
    std::optional<NetworkIdentity> network_id_{};
    std::optional<pa::PrinterSession> session_{};
    NetworkTick expiry_{};
    AdvisoryRevisions revisions_{};
    bool terminal_{};
    void retire(NetworkTick now) noexcept {
        if(session_&&network_id_){
            (void)transport_.end(*network_id_,session_->session,now);
            (void)model_.end(*session_,now);
        }
        session_.reset();network_id_.reset();revisions_={};expiry_=0;
    }
    bool sync(std::optional<NetworkTick> now) noexcept {
        if(terminal_)return false;
        auto live=addressed_identity(network_.current(now),now);
        if(!now||(last_now_&&*now<*last_now_)){
            if(session_&&network_id_)(void)transport_.end(*network_id_,session_->session,std::nullopt);
            (void)model_.view(std::nullopt);terminal_=true;
            session_.reset();network_id_.reset();revisions_={};expiry_=0;return false;
        }
        last_now_=now;
        if(session_&&(live!=network_id_||*now>=expiry_))retire(*now);
        return live.has_value();
    }
public:
    NativePrinterAdvisory(NetworkStatusPort p,pa::AdvisoryConfig c) noexcept:
        network_(p),transport_(p),config_(c),model_(c),terminal_(c.source.provider!=Provider||model_.terminal()){}
    NativePrinterAdvisory(NativePrinterAdvisory const&)=delete;
    NativePrinterAdvisory& operator=(NativePrinterAdvisory const&)=delete;
    [[nodiscard]] bool begin(NetworkIdentity id,std::uint64_t session,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||session_||transport_.begin(id,session,expiry,now)!=SessionResult::accepted)return false;
        pa::PrinterSession next{config_.source,id.link,session};
        if(model_.begin(next,now)!=pa::AdvisoryResult::accepted){(void)transport_.end(id,session,now);terminal_=true;return false;}
        network_id_=id;session_=next;expiry_=expiry;return true;
    }
    [[nodiscard]] SessionResult start(SessionToken t,std::size_t size,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
        return sync(now)&&session_?transport_.start(t,size,expiry,now):SessionResult::refused;
    }
    [[nodiscard]] SessionResult fragment(SessionToken t,std::size_t offset,std::span<std::uint8_t const> data,bool final,std::optional<NetworkTick> now) noexcept {
        return sync(now)&&session_?transport_.fragment(t,offset,data,final,now):SessionResult::refused;
    }
    [[nodiscard]] AdvisoryIngest ingest(SessionToken t,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!session_||t.lane!=Lane||t.network!=network_id_||t.session!=session_->session)return AdvisoryIngest::refused;
        std::optional<ProtocolMessage> message;
        if constexpr(Lane==TransportLane::http){
            auto h=HttpResponseReader(consumer(Provider),transport_.port()).read(t,now);
            if(h)message=ProtocolMessage{h->token,h->size,h->body};
        }else if constexpr(Lane==TransportLane::mqtt){
            message=MqttMessageReader(consumer(Provider),transport_.port()).read(t,"thermion/advisory",now);
        }else message=WebSocketMessageReader(consumer(Provider),transport_.port()).read(t,now);
        if(!message||message->token!=t||!message->size||message->size>message->body.size()||!sync(now)||!session_)return AdvisoryIngest::refused;
        auto bytes=std::string_view(reinterpret_cast<char const*>(message->body.data()),message->size);
        auto patch=pa::PrinterAdvisorySchema::decode(bytes,*session_);
        if(!patch||patch->sequence!=t.operation||model_.update(*patch,now)!=pa::AdvisoryResult::accepted)return AdvisoryIngest::refused;
        if(patch->activity)revisions_.activity=patch->sequence;
        if(patch->progress_permille)revisions_.progress=patch->sequence;
        if(patch->chamber_milli_c)revisions_.chamber=patch->sequence;
        return AdvisoryIngest::accepted;
    }
    [[nodiscard]] SessionResult notify(SessionToken t,bool ok,std::optional<NetworkTick> now) noexcept {
        return sync(now)&&session_?transport_.notify(t,ok,now):SessionResult::refused;
    }
    [[nodiscard]] SessionResult cancel(SessionToken t,std::optional<NetworkTick> now) noexcept {
        return sync(now)&&session_?transport_.cancel(t,now):SessionResult::refused;
    }
    [[nodiscard]] bool end(NetworkIdentity id,std::uint64_t session,std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!session_||network_id_!=id||session_->session!=session)return false;
        retire(*now);return true;
    }
    [[nodiscard]] NativeAdvisory view(std::optional<NetworkTick> now) noexcept {
        if(!sync(now)||!session_)return {};
        auto v=model_.view(now);
        return {network_id_,Lane,v,{v.activity?revisions_.activity:0,v.progress_permille?revisions_.progress:0,v.chamber_milli_c?revisions_.chamber:0}};
    }
    [[nodiscard]] AdvisoryPort port() & noexcept {
        return {this,[](void* p,std::optional<NetworkTick> now) noexcept{return static_cast<NativePrinterAdvisory*>(p)->view(now);}};
    }
    AdvisoryPort port() &&=delete;
};
extern template class NativePrinterAdvisory<pa::PrinterProvider::bambu,TransportLane::http>;
extern template class NativePrinterAdvisory<pa::PrinterProvider::bambu,TransportLane::mqtt>;
extern template class NativePrinterAdvisory<pa::PrinterProvider::klipper,TransportLane::http>;
extern template class NativePrinterAdvisory<pa::PrinterProvider::klipper,TransportLane::websocket>;
extern template class NativePrinterAdvisory<pa::PrinterProvider::snapmaker,TransportLane::http>;
extern template class NativePrinterAdvisory<pa::PrinterProvider::snapmaker,TransportLane::websocket>;
extern template class NativePrinterAdvisory<pa::PrinterProvider::prusa,TransportLane::http>;
}
