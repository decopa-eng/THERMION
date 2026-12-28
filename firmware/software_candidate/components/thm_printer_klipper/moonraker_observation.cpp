#include "thm/moonraker_observation.hpp"
#include "bounded_json_syntax.hpp"
#include <charconv>
#include <cmath>
namespace thm::candidate {
namespace {
// Syntax is checked first. Closed selected-field query, exact unescaped keys;
// duplicates and unexpected fields reject rather than choosing one value.
class Decoder {
    std::string_view s_;
    void ws() noexcept {while(!s_.empty()&&(s_.front()==' '||s_.front()=='\n'||s_.front()=='\r'||s_.front()=='\t'))s_.remove_prefix(1);}
    bool eat(char c) noexcept {ws();if(s_.empty()||s_.front()!=c)return false;s_.remove_prefix(1);return true;}
    std::optional<std::string_view> word() noexcept {
        if(!eat('"'))return {};
        auto end=s_.find('"');if(end==s_.npos)return {};
        auto w=s_.substr(0,end);if(w.find('\\')!=w.npos)return {};
        s_.remove_prefix(end+1);return w;
    }
    std::optional<double> number() noexcept {
        ws();if(s_.empty())return {};
        double v{};auto r=std::from_chars(s_.data(),s_.data()+s_.size(),v);
        if(r.ec!=std::errc{}||!std::isfinite(v)||std::signbit(v))return {};
        s_.remove_prefix(static_cast<std::size_t>(r.ptr-s_.data()));return v;
    }
    template<class F> bool object(F f) noexcept {
        if(!eat('{'))return false;
        if(eat('}'))return true;
        for(;;){auto k=word();if(!k||!eat(':')||!f(*k))return false;if(eat('}'))return true;if(!eat(','))return false;}
    }
public:
    explicit Decoder(std::string_view s) noexcept:s_(s){}
    std::optional<MoonrakerObservation> parse() noexcept {
        MoonrakerObservation out{};bool result{},time{},status{},hooks{},stats{},sd{};
        std::optional<std::string_view> ready,state;std::optional<double> progress;
        bool ok=object([&](auto k){
            if(k!="result"||result)return false;
            result=true;return object([&](auto field){
                if(field=="eventtime"&&!time){time=true;auto n=number();if(!n)return false;out.eventtime=*n;return true;}
                if(field!="status"||status)return false;
                status=true;return object([&](auto name){
                    if(name=="webhooks"&&!hooks){hooks=true;return object([&](auto key){if(key!="state"||ready)return false;ready=word();return ready.has_value();});}
                    if(name=="print_stats"&&!stats){stats=true;return object([&](auto key){if(key!="state"||state)return false;state=word();return state.has_value();});}
                    if(name=="virtual_sdcard"&&!sd){sd=true;return object([&](auto key){if(key!="progress"||progress)return false;progress=number();return progress&&*progress<=1.0;});}
                    return false;
                });
            });
        });
        ws();if(!ok||!s_.empty()||!result||!time||!status)return {};
        if(ready&&*ready!="ready"&&*ready!="startup"&&*ready!="shutdown"&&*ready!="error")return {};
        if(state){
            if(*state=="printing")out.activity=pa::PrinterActivity::printing;
            else if(*state=="paused")out.activity=pa::PrinterActivity::paused;
            else if(*state=="error")out.activity=pa::PrinterActivity::fault;
            else if(*state=="standby"||*state=="complete"||*state=="cancelled")out.activity=pa::PrinterActivity::idle;
            else return {};
        }
        if(ready!="ready")out.activity.reset();
        // Progress is a file-position estimate, meaningful here only for an active or paused job.
        if(progress&&(out.activity==pa::PrinterActivity::printing||out.activity==pa::PrinterActivity::paused))
            out.progress=static_cast<std::uint16_t>(*progress*1000.0+0.5);
        return out;
    }
};
}
std::optional<MoonrakerObservation> decode_moonraker(std::string_view s) noexcept {
    if(pa::BoundedJsonSyntax::validate(s,session_capacity,4,48)!=pa::JsonSyntax::valid)return {};
    return Decoder(s).parse();
}
MoonrakerOwner::MoonrakerOwner(NetworkStatusPort n,pa::AdvisoryConfig c) noexcept:
    network_(n),session_(n),config_(c),model_(c),terminal_(c.source.provider!=pa::PrinterProvider::klipper||!c.activity_supported||!c.progress_supported||model_.terminal()){}
void MoonrakerOwner::retire(NetworkTick now) noexcept {
    if(printer_&&id_){(void)session_.end(*id_,printer_->session,now);(void)model_.end(*printer_,now);}
    id_.reset();printer_.reset();eventtime_.reset();revision_=expiry_=0;
}
bool MoonrakerOwner::sync(std::optional<NetworkTick> now) noexcept {
    if(terminal_)return false;
    if(!now||(last_now_&&*now<*last_now_)){
        if(printer_&&id_)(void)session_.end(*id_,printer_->session,std::nullopt);
        (void)model_.view(std::nullopt);terminal_=true;id_.reset();printer_.reset();return false;
    }
    last_now_=now;auto live=addressed_identity(network_.current(now),now);
    if(printer_&&(live!=id_||*now>=expiry_))retire(*now);
    return live.has_value();
}
bool MoonrakerOwner::begin(NetworkIdentity id,std::uint64_t s,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||printer_||session_.begin(id,s,expiry,now)!=SessionResult::accepted)return false;
    pa::PrinterSession next{config_.source,id.link,s};
    if(model_.begin(next,now)!=pa::AdvisoryResult::accepted){(void)session_.end(id,s,now);terminal_=true;return false;}
    id_=id;printer_=next;expiry_=expiry;return true;
}
bool MoonrakerOwner::restart(NetworkIdentity id,std::uint64_t s,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||expiry<=*now)return false;
    if(printer_){
        if(id_!=id||s<=printer_->session)return false;
        retire(*now);
    }
    return begin(id,s,expiry,now);
}
SessionResult MoonrakerOwner::start(SessionToken t,std::size_t size,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    return sync(now)&&printer_?session_.start(t,size,expiry,now):SessionResult::refused;
}
SessionResult MoonrakerOwner::fragment(SessionToken t,std::size_t offset,std::span<std::uint8_t const> data,bool final,std::optional<NetworkTick> now) noexcept {
    return sync(now)&&printer_?session_.fragment(t,offset,data,final,now):SessionResult::refused;
}
bool MoonrakerOwner::ingest(SessionToken t,std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||!printer_||t.lane!=TransportLane::http||t.network!=id_||t.session!=printer_->session)return false;
    auto payload=NetworkSessionReader(SessionConsumer::klipper,TransportLane::http,session_.port()).read(t,now);
    if(!payload)return false; // incomplete or already consumed: do not mutate observation
    auto h=parse_http_response(*payload);
    if(!h){retire(*now);return false;}
    auto obs=decode_moonraker({reinterpret_cast<char const*>(h->body.data()),h->size});
    if(!sync(now)||!printer_)return false;
    if(!obs||(eventtime_&&obs->eventtime<=*eventtime_)){retire(*now);return false;}
    // Local receipt tick, not a synchronized measurement time. Omitted fields
    // replace older data with explicit unknown for this full query response.
    pa::PrinterPatch p{*printer_,t.operation,pa::AdvisoryField<pa::PrinterActivity>{*now,obs->activity},pa::AdvisoryField<std::uint16_t>{*now,obs->progress},{}};
    if(model_.update(p,now)!=pa::AdvisoryResult::accepted){retire(*now);return false;}
    eventtime_=obs->eventtime;revision_=t.operation;return true;
}
SessionResult MoonrakerOwner::notify(SessionToken t,bool ok,std::optional<NetworkTick> now) noexcept {
    return sync(now)&&printer_?session_.notify(t,ok,now):SessionResult::refused;
}
NativeAdvisory MoonrakerOwner::view(std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||!printer_)return {};
    auto v=model_.view(now);return {id_,TransportLane::http,v,{v.activity?revision_:0,v.progress_permille?revision_:0,0}};
}
AdvisoryPort MoonrakerOwner::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{return static_cast<MoonrakerOwner*>(p)->view(now);}};
}
}
