#include "thm/prusalink_observation.hpp"
#include "bounded_json_syntax.hpp"
#include <charconv>
#include <cmath>
namespace thm::candidate {
namespace {
// The complete syntax is validated before extracting only documented fields.
// Unknown values are skipped without interpretation; keys in the inspected
// objects must be unescaped and unique. Nested ignored objects are opaque.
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
    bool skip() noexcept {
        ws();std::size_t i{},depth{};bool quoted{},escaped{};
        for(;i<s_.size();++i){char c=s_[i];
            if(quoted){if(escaped)escaped=false;else if(c=='\\')escaped=true;else if(c=='"')quoted=false;continue;}
            if(c=='"'){quoted=true;continue;}
            if(c=='{'||c=='['){++depth;continue;}
            if(c=='}'||c==']'){if(!depth)break;--depth;continue;}
            if(c==','&&!depth)break;
        }
        if(!i||depth||quoted)return false;
        s_.remove_prefix(i);return true;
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
        std::array<std::string_view,24> keys{};std::size_t count{};
        for(;;){auto k=word();if(!k||count==keys.size()||!eat(':'))return false;
            for(std::size_t i=0;i<count;++i)if(keys[i]==*k)return false;
            keys[count++]=*k;if(!f(*k))return false;
            if(eat('}'))return true;
            if(!eat(','))return false;
        }
    }
public:
    explicit Decoder(std::string_view s) noexcept:s_(s){}
    std::optional<PrusaLinkObservation> parse() noexcept {
        PrusaLinkObservation out{};std::optional<std::string_view> state;std::optional<double> progress;bool health_present{};std::optional<bool> healthy;
        bool ok=object([&](auto key){
            if(key=="error")return false;
            if(key=="printer")return object([&](auto field){
                if(field=="state"){state=word();return state.has_value();}
                if(field=="status_printer"){
                    health_present=true;return object([&](auto k){
                        if(k!="ok")return skip();
                        ws();if(s_.starts_with("true")){s_.remove_prefix(4);healthy=true;return true;}
                        if(s_.starts_with("false")){s_.remove_prefix(5);healthy=false;return true;}
                        return false;
                    });
                }
                return skip();
            });
            if(key=="job")return object([&](auto field){if(field!="progress")return skip();progress=number();return progress&&*progress<=100.0;});
            return skip();
        });
        ws();if(!ok||!s_.empty()||!state)return {};
        if(*state=="PRINTING")out.activity=pa::PrinterActivity::printing;
        else if(*state=="PAUSED")out.activity=pa::PrinterActivity::paused;
        else if(*state=="ERROR")out.activity=pa::PrinterActivity::fault;
        else if(*state=="IDLE"||*state=="FINISHED"||*state=="STOPPED"||*state=="READY")out.activity=pa::PrinterActivity::idle;
        else if(*state!="BUSY"&&*state!="ATTENTION")return {}; // unknown activity, not idle
        if(health_present&&healthy!=true)out.activity.reset();
        if(progress&&(out.activity==pa::PrinterActivity::printing||out.activity==pa::PrinterActivity::paused))
            out.progress=static_cast<std::uint16_t>(*progress*10.0+0.5);
        return out;
    }
};
}
std::optional<PrusaLinkObservation> decode_prusalink(std::string_view s) noexcept {
    if(pa::BoundedJsonSyntax::validate(s,session_capacity,6,96)!=pa::JsonSyntax::valid)return {};
    return Decoder(s).parse();
}
PrusaLinkOwner::PrusaLinkOwner(NetworkStatusPort n,pa::AdvisoryConfig c) noexcept:
    network_(n),session_(n),config_(c),model_(c),terminal_(c.source.provider!=pa::PrinterProvider::prusa||!c.activity_supported||!c.progress_supported||model_.terminal()){}
void PrusaLinkOwner::retire(NetworkTick now) noexcept {
    if(printer_&&id_){(void)session_.end(*id_,printer_->session,now);(void)model_.end(*printer_,now);}
    id_.reset();printer_.reset();revision_=expiry_=0;
}
bool PrusaLinkOwner::sync(std::optional<NetworkTick> now) noexcept {
    if(terminal_)return false;
    if(!now||(last_now_&&*now<*last_now_)){
        if(printer_&&id_)(void)session_.end(*id_,printer_->session,std::nullopt);
        (void)model_.view(std::nullopt);terminal_=true;id_.reset();printer_.reset();return false;
    }
    last_now_=now;auto live=addressed_identity(network_.current(now),now);
    if(printer_&&(live!=id_||*now>=expiry_))retire(*now);
    return live.has_value();
}
bool PrusaLinkOwner::begin(NetworkIdentity id,std::uint64_t s,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||printer_||session_.begin(id,s,expiry,now)!=SessionResult::accepted)return false;
    pa::PrinterSession next{config_.source,id.link,s};
    if(model_.begin(next,now)!=pa::AdvisoryResult::accepted){(void)session_.end(id,s,now);terminal_=true;return false;}
    id_=id;printer_=next;expiry_=expiry;return true;
}
bool PrusaLinkOwner::restart(NetworkIdentity id,std::uint64_t s,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||expiry<=*now)return false;
    if(printer_){
        if(id_!=id||s<=printer_->session)return false;
        retire(*now);
    }
    return begin(id,s,expiry,now);
}
SessionResult PrusaLinkOwner::start(SessionToken t,std::size_t size,NetworkTick expiry,std::optional<NetworkTick> now) noexcept {
    return sync(now)&&printer_?session_.start(t,size,expiry,now):SessionResult::refused;
}
SessionResult PrusaLinkOwner::fragment(SessionToken t,std::size_t offset,std::span<std::uint8_t const> data,bool final,std::optional<NetworkTick> now) noexcept {
    return sync(now)&&printer_?session_.fragment(t,offset,data,final,now):SessionResult::refused;
}
bool PrusaLinkOwner::ingest(SessionToken t,std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||!printer_||t.lane!=TransportLane::http||t.network!=id_||t.session!=printer_->session)return false;
    auto payload=NetworkSessionReader(SessionConsumer::prusa,TransportLane::http,session_.port()).read(t,now);
    if(!payload)return false; // incomplete or already consumed: do not mutate observation
    auto h=parse_http_response(*payload);
    if(!h){retire(*now);return false;}
    auto obs=decode_prusalink({reinterpret_cast<char const*>(h->body.data()),h->size});
    if(!sync(now)||!printer_)return false;
    if(!obs){retire(*now);return false;}
    // Local receipt tick, not a synchronized measurement time. Omitted fields
    // replace older data with explicit unknown for this full query response.
    pa::PrinterPatch p{*printer_,t.operation,pa::AdvisoryField<pa::PrinterActivity>{*now,obs->activity},pa::AdvisoryField<std::uint16_t>{*now,obs->progress},{}};
    if(model_.update(p,now)!=pa::AdvisoryResult::accepted){retire(*now);return false;}
    revision_=t.operation;return true;
}
SessionResult PrusaLinkOwner::notify(SessionToken t,bool ok,std::optional<NetworkTick> now) noexcept {
    return sync(now)&&printer_?session_.notify(t,ok,now):SessionResult::refused;
}
NativeAdvisory PrusaLinkOwner::view(std::optional<NetworkTick> now) noexcept {
    if(!sync(now)||!printer_)return {};
    auto v=model_.view(now);return {id_,TransportLane::http,v,{v.activity?revision_:0,v.progress_permille?revision_:0,0}};
}
AdvisoryPort PrusaLinkOwner::port() & noexcept {
    return {this,[](void* p,std::optional<NetworkTick> now) noexcept{return static_cast<PrusaLinkOwner*>(p)->view(now);}};
}
}
