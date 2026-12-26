#include "offline/printer_advisory_consumer.hpp"
#include <cstdio>
#include <string>
#include <limits>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=Result;using I=PipelineIngest;using P=PrinterProvider;
using Pipeline=PrinterAdvisoryPipeline<256>;
constexpr AdvisoryConfig config(P p){return {{p,11,22},true,true,true,5,-10000,100000};}
std::string_view name(P p){
    switch(p){case P::bambu:return "bambu";case P::klipper:return "klipper";
    case P::snapmaker:return "snapmaker";case P::prusa:return "prusa";}
    return {};
}
std::string msg(PrinterSession s,std::uint64_t seq,std::string_view fields){
    return "{\"provider\":\""+std::string(name(s.source.provider))+"\",\"model\":11,\"firmware\":22,\"link\":"+
        std::to_string(s.link)+",\"session\":"+std::to_string(s.session)+",\"sequence\":"+
        std::to_string(seq)+","+std::string(fields)+"}";
}
void exercise(Lane lane,P provider){
    auto cfg=config(provider);Pipeline owner(lane,cfg);
    PrinterSession s{cfg.source,1,1};Token t{lane,1,1,1};
    auto ingest=[&](std::string_view fields,Tick now,Tick expiry){
        auto text=msg(s,t.operation,fields);
        auto bytes=std::span(reinterpret_cast<std::uint8_t const*>(text.data()),text.size());
        check(owner.start(t,bytes.size(),expiry,now)==R::accepted,"start");
        check(owner.fragment(t,0,bytes,true,now)==R::complete,"complete");
        check(owner.ingest(t,now)==I::observation_accepted,"ingest");
        check(owner.notify(t,true,now)==R::notified,"retire operation");
        ++t.operation;
    };
    check(!recheck_advisory(owner,{},s,0,5).identity,"no session");
    check(owner.link(1,true,0)==R::accepted&&owner.begin(s,20,0)==R::accepted,"begin");
    ingest(R"("activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":0},"chamber_milli_c":{"at":0,"value":null})",0,10);
    auto cached=owner.view(0);
    auto v=recheck_advisory(owner,cached,s,0,5);
    check(v.identity==s&&v.evaluated_at==0&&v.activity&&v.activity->value==PrinterActivity::printing&&
        v.progress_permille&&v.progress_permille->value==0&&v.chamber_milli_c&&!v.chamber_milli_c->value,"known zero and unknown distinct");
    auto forged=cached;forged.activity->value=PrinterActivity::idle;
    v=recheck_advisory(owner,forged,s,0,5);
    check(!v.activity&&v.progress_permille&&v.chamber_milli_c,"changed value not confirmed");
    forged=cached;forged.activity->observed_at=1;
    check(!recheck_advisory(owner,forged,s,0,5).activity,"future field");
    forged=cached;forged.evaluated_at=1;
    check(!recheck_advisory(owner,forged,s,0,5).identity,"future capture");
    forged=cached;forged.evaluated_at.reset();
    check(!recheck_advisory(owner,forged,s,0,5).identity,"missing capture");
    auto wrong=s;++wrong.source.firmware;
    check(!recheck_advisory(owner,cached,wrong,0,5).identity,"wrong expected source");
    forged=cached;forged.identity=wrong;
    check(!recheck_advisory(owner,forged,s,0,5).identity,"wrong copied source");
    check(!recheck_advisory(owner,cached,s,0,0).identity,"invalid consumer policy");
    // Same-tick value change invalidates the old field even at age zero.
    ingest(R"("activity":{"at":0,"value":"paused"})",0,10);
    v=recheck_advisory(owner,cached,s,0,5);
    check(!v.activity&&v.progress_permille&&v.chamber_milli_c,"same tick replacement");
    auto replacement=owner.view(0);
    check(recheck_advisory(owner,replacement,s,0,5).activity.has_value(),"replacement confirmed");
    ingest(R"("progress_permille":{"at":2,"value":null})",2,10);
    v=recheck_advisory(owner,replacement,s,2,5);
    check(v.activity&&!v.progress_permille&&v.chamber_milli_c,"unknown transition not old zero");
    auto newer=owner.view(2);
    forged=newer;forged.progress_permille.reset();
    v=recheck_advisory(owner,forged,s,2,5);
    check(!v.progress_permille&&v.activity,"omission no substitution");
    forged=newer;forged.evaluated_at=1;
    v=recheck_advisory(owner,forged,s,2,5);
    check(!v.progress_permille&&v.activity,"field later than capture rejected");
    v=recheck_advisory(owner,newer,s,3,1);
    check(!v.activity&&!v.chamber_milli_c&&v.progress_permille,"stricter consumer age");
    v=recheck_advisory(owner,newer,s,5,5);
    check(v.activity&&v.progress_permille&&v.chamber_milli_c,"inclusive age boundary");
    v=recheck_advisory(owner,newer,s,6,100);
    check(!v.activity&&!v.chamber_milli_c&&v.progress_permille,"owner expiry cannot be relaxed");
    check(owner.link(1,false,6)==R::accepted,"disconnect");
    check(!recheck_advisory(owner,newer,s,6,5).identity,"retained copy after disconnect");
    check(owner.link(2,true,6)==R::accepted,"new link");
    auto old=s;s.link=2;s.session=2;t={lane,2,2,1};
    check(owner.begin(s,10,6)==R::accepted,"new session");
    check(!recheck_advisory(owner,newer,old,6,5).identity,"old identity after reconnect");
    check(!recheck_advisory(owner,newer,s,6,5).identity,"old copy cannot relabel");
    ingest(R"("activity":{"at":6,"value":"printing"})",6,9);
    auto recent=owner.view(6);
    check(recheck_advisory(owner,recent,s,9,5).activity.has_value(),"before session expiry");
    check(!recheck_advisory(owner,recent,s,10,5).identity,"exclusive lease expiry");
    ++s.session;check(owner.begin(s,20,10)==R::accepted,"fresh session same link");
    check(!recheck_advisory(owner,{},s,9,5).identity&&owner.terminal(),"invalid cache cannot mask regression");
    check(owner.link(3,true,11)==R::refused,"terminal no recovery");
}
constexpr bool boundary(){
    using namespace advisory_consumer_detail;
    constexpr auto top=std::numeric_limits<Tick>::max();
    AdvisoryPatch<std::uint16_t> p=AdvisoryField<std::uint16_t>{top-1,0};
    return confirmed_field(p,p,top-1,top,1).has_value()&&
        !confirmed_field(p,p,top-2,top,1)&&!confirmed_field(p,p,top-1,top-2,1);
}
static_assert(boundary());
}
int main(){
    for(auto lane:{Lane::http,Lane::mqtt,Lane::websocket})
        for(auto provider:{P::bambu,P::klipper,P::snapmaker,P::prusa})exercise(lane,provider);
    Pipeline missing(Lane::http,config(P::bambu));PrinterSession s{config(P::bambu).source,1,1};
    check(missing.link(1,true,0)==R::accepted&&missing.begin(s,2,0)==R::accepted,"missing clock fixture");
    check(!recheck_advisory(missing,{},s,{},5).identity&&missing.terminal(),"missing clock even invalid cache");
    check(boundary(),"integer boundary");
    std::printf("THERMION_OFFLINE_ADVISORY_CONSUMER %u/%u\n",n-failed,n);
    return failed?1:0;
}
