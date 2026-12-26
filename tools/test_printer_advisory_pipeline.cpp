#include "offline/printer_advisory_pipeline.hpp"
#include <cstdio>
#include <string>
#include <type_traits>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=Result;using I=PipelineIngest;using P=PrinterProvider;
using Pipeline=PrinterAdvisoryPipeline<256>;
static_assert(!std::is_copy_constructible_v<Pipeline>);
constexpr AdvisoryConfig config(P p){return {{p,11,22},true,true,true,5,-10000,100000};}
std::string_view name(P p){
    switch(p){case P::bambu:return "bambu";case P::klipper:return "klipper";
    case P::snapmaker:return "snapmaker";case P::prusa:return "prusa";}
    return {};
}
std::string msg(PrinterSession s,std::uint64_t seq,std::string_view field){
    return "{\"provider\":\""+std::string(name(s.source.provider))+"\",\"model\":"+std::to_string(s.source.model)+
        ",\"firmware\":"+std::to_string(s.source.firmware)+",\"link\":"+std::to_string(s.link)+
        ",\"session\":"+std::to_string(s.session)+",\"sequence\":"+std::to_string(seq)+","+std::string(field)+"}";
}
std::span<std::uint8_t const> bytes(std::string_view s){
    return {reinterpret_cast<std::uint8_t const*>(s.data()),s.size()};
}
void exercise(Lane lane,P provider){
    auto cfg=config(provider);Pipeline pipe(lane,cfg);
    PrinterSession s{cfg.source,1,1};
    Token t{lane,1,1,1};
    auto submit=[&](std::string const& text,Tick now,Tick expiry){
        check(pipe.start(t,text.size(),expiry,now)==R::accepted,"start message");
        auto span=bytes(text);auto split=span.size()/2;
        check(pipe.fragment(t,0,span.first(split),false,now)==R::accepted,"fragment one");
        check(pipe.ingest(t,now)==I::unavailable,"partial cannot ingest");
        check(pipe.fragment(t,split,span.subspan(split),true,now)==R::complete,"fragment two");
        return pipe.ingest(t,now);
    };
    check(pipe.begin(s,20,0)==R::refused,"no link");
    check(pipe.link(1,true,0)==R::accepted,"link");
    auto other=s;++other.source.firmware;
    check(pipe.begin(other,20,0)==R::refused,"wrong fixture source");
    check(pipe.begin(s,20,0)==R::accepted,"session");
    check(pipe.begin(s,20,0)==R::refused,"no replacement");
    check(pipe.start(t,257,10,0)==R::refused,"capacity");
    check(submit(msg(s,1,R"("activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":0})"),0,10)==I::observation_accepted,"accepted");
    auto v=pipe.view(0);check(v.identity==s&&v.activity&&v.activity->value==PrinterActivity::printing&&v.progress_permille&&v.progress_permille->value==0,"typed observation");
    check(pipe.ingest(t,0)==I::unavailable,"one consumption");
    check(pipe.notify(t,false,0)==R::notification_failed,"notification failure separate");
    check(pipe.view(0).activity.has_value(),"notification not rollback");
    check(pipe.start(t,1,10,0)==R::refused,"retired operation");
    ++t.operation;
    check(submit(msg(s,9,R"("activity":{"at":1,"value":"idle"})"),1,10)==I::schema_refused,"sequence differs from operation");
    check(pipe.notify(t,true,1)==R::notified,"notification independent of schema");
    v=pipe.view(1);check(v.activity&&v.activity->value==PrinterActivity::printing,"no rejected mutation");
    ++t.operation;
    check(submit(msg(other,t.operation,R"("activity":{"at":1,"value":"idle"})"),1,10)==I::schema_refused,"wrong wire source");
    check(pipe.notify(t,false,1)==R::notification_failed,"retire rejected");
    ++t.operation;
    check(submit(msg(s,t.operation,R"("activity":{"at":2,"value":"idle"},"\u0061ctivity":{"at":2,"value":null})"),2,10)==I::schema_refused,"duplicate normalized key");
    check(pipe.cancel(t,2)==R::retired,"cancel rejected");
    ++t.operation;
    check(submit(msg(s,t.operation,R"("chamber_milli_c":{"at":2,"value":100001})"),2,10)==I::observation_refused,"typed range refused");
    check(pipe.notify(t,false,2)==R::notification_failed,"retire invalid observation");
    ++t.operation;
    check(submit(msg(s,t.operation,R"("progress_permille":{"at":2,"value":null})"),2,10)==I::observation_accepted,"explicit unknown");
    check(pipe.notify(t,true,2)==R::notified,"retire");
    v=pipe.view(5);check(v.activity&&v.activity->observed_at==0&&v.progress_permille&&v.progress_permille->observed_at==2,"independent freshness");
    v=pipe.view(6);check(!v.activity&&v.progress_permille&&!v.progress_permille->value,"expired only old field");
    ++t.operation;
    auto fresh=msg(s,t.operation,R"("activity":{"at":6,"value":"idle"})");
    check(pipe.start(t,fresh.size(),10,6)==R::accepted,"start old link");
    check(pipe.fragment(t,0,bytes(fresh).first(2),false,6)==R::accepted,"partial old link");
    check(pipe.link(1,false,6)==R::accepted&&!pipe.view(6).identity,"disconnect retires both");
    check(pipe.link(1,true,6)==R::refused,"no link revival");
    check(pipe.link(2,true,6)==R::accepted,"new link");
    auto next=s;next.link=2;next.session=2;
    check(pipe.begin(next,12,6)==R::accepted,"new session");
    v=pipe.view(6);check(v.identity==next&&!v.activity&&!v.progress_permille,"no inherited observation");
    check(pipe.fragment(t,2,bytes(fresh).subspan(2),true,6)==R::refused,"old fragment rejected");
    check(pipe.end(s,6)==R::refused,"old end rejected");
    t={lane,2,2,1};
    check(submit(msg(next,1,R"("activity":{"at":7,"value":"idle"})"),7,11)==I::observation_accepted,"new observation");
    check(pipe.notify(t,true,7)==R::notified,"retire new");
    check(pipe.link(1,false,7)==R::refused&&pipe.view(7).identity==next,"stale link event no retirement");
    check(pipe.link(2,true,7)==R::accepted&&pipe.view(7).activity.has_value(),"same link no reset");
    ++t.operation;
    auto complete=msg(next,t.operation,R"("activity":{"at":8,"value":"printing"})");
    check(pipe.start(t,complete.size(),10,8)==R::accepted&&pipe.fragment(t,0,bytes(complete),true,8)==R::complete,"operation before expiry");
    check(pipe.ingest(t,10)==I::unavailable,"exclusive operation expiry");
    check(pipe.view(10).activity&&pipe.view(10).activity->value==PrinterActivity::idle,"no expired operation update");
    check(pipe.view(12).identity==std::nullopt,"lease exclusive even without transport event");
    check(pipe.begin(next,20,12)==R::refused,"retired session not reused");
    ++next.session;check(pipe.begin(next,20,12)==R::accepted,"explicit new session");
    check(pipe.end(next,12)==R::retired&&!pipe.view(12).identity,"end both");
    ++next.session;check(pipe.begin(next,20,12)==R::accepted,"another session");
    check(pipe.link(3,true,12)==R::accepted&&!pipe.view(12).identity,"new connected generation retires both");
    ++next.session;next.link=3;
    check(pipe.begin(next,20,12)==R::accepted,"new generation session");
    check(pipe.start({lane,3,next.session,1},1,19,15)==R::accepted,"advance transport clock");
    check(!pipe.view(14).identity&&pipe.terminal(),"regression terminal even when advisory clock lags");
    check(pipe.link(4,true,16)==R::refused,"terminal no revival");
}
}
int main(){
    for(auto lane:{Lane::http,Lane::mqtt,Lane::websocket})
        for(auto provider:{P::bambu,P::klipper,P::snapmaker,P::prusa})exercise(lane,provider);
    Pipeline missing(Lane::http,config(P::bambu));
    check(missing.link(1,true,0)==R::accepted,"valid clock");
    check(!missing.view({}).identity&&missing.terminal(),"missing clock terminal");
    auto cfg=config(P::bambu);cfg.maximum_age=0;
    Pipeline invalid(Lane::http,cfg);check(invalid.terminal(),"invalid config");
    Pipeline bad_lane(static_cast<Lane>(255),config(P::bambu));check(bad_lane.terminal(),"invalid lane");
    std::printf("THERMION_OFFLINE_PRINTER_PIPELINE %u/%u\n",n-failed,n);
    return failed?1:0;
}
