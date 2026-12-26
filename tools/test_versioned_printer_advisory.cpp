#include "offline/versioned_printer_advisory.hpp"
#include <cstdio>
#include <string>
#include <limits>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=Result;using I=PipelineIngest;using P=PrinterProvider;
using Owner=VersionedPrinterAdvisoryPipeline<256>;
static_assert(!std::is_copy_constructible_v<Owner>);
constexpr AdvisoryConfig config(P p){return {{p,11,22},true,true,true,5,-10000,100000};}
std::string_view name(P p){
    switch(p){case P::bambu:return "bambu";case P::klipper:return "klipper";
    case P::snapmaker:return "snapmaker";case P::prusa:return "prusa";}
    return {};
}
std::string message(PrinterSession id,std::uint64_t seq,std::string_view fields){
    return "{\"provider\":\""+std::string(name(id.source.provider))+"\",\"model\":11,\"firmware\":22,\"link\":"+
        std::to_string(id.link)+",\"session\":"+std::to_string(id.session)+",\"sequence\":"+
        std::to_string(seq)+","+std::string(fields)+"}";
}
void exercise(Lane lane,P provider){
    auto cfg=config(provider);Owner owner(lane,cfg);
    PrinterSession id{cfg.source,1,1};Token token{lane,1,1,1};
    auto send=[&](std::string_view fields,Tick now,I expected){
        auto text=message(id,token.operation,fields);
        auto data=std::span(reinterpret_cast<std::uint8_t const*>(text.data()),text.size());
        check(owner.start(token,data.size(),now+2,now)==R::accepted,"start");
        check(owner.fragment(token,0,data,true,now)==R::complete,"complete");
        check(owner.ingest(token,now)==expected,"ingest");
        check(owner.ingest(token,now)==I::unavailable,"no repeat");
        check(owner.notify(token,false,now)==R::notification_failed,"notification distinct");
        ++token.operation;
    };
    check(owner.link(1,true,0)==R::accepted&&owner.begin(id,20,0)==R::accepted,"begin");
    send(R"("activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":0},"chamber_milli_c":{"at":0,"value":null})",0,I::observation_accepted);
    auto original=owner.view(0);
    check(original.revisions.activity==1&&original.revisions.progress==1&&original.revisions.chamber==1,"initial stamps");
    send(R"("activity":{"at":0,"value":"paused"})",0,I::observation_accepted);
    send(R"("activity":{"at":0,"value":"printing"})",0,I::observation_accepted);
    auto current=owner.view(0);
    check(current.observation.activity&&original.observation.activity&&
          current.observation.activity->value==original.observation.activity->value&&
          current.observation.activity->observed_at==original.observation.activity->observed_at&&current.revisions.activity==3,"ABA same value and tick");
    auto v=recheck_versioned_advisory(owner,original,id,0,5);
    check(!v.observation.activity&&v.revisions.activity==0&&v.observation.progress_permille&&v.revisions.progress==1&&v.observation.chamber_milli_c,"ABA rejected, omissions preserved");
    send(R"("progress_permille":{"at":0,"value":0})",0,I::observation_accepted);
    v=recheck_versioned_advisory(owner,current,id,0,5);
    check(v.observation.activity&&v.revisions.activity==3&&!v.observation.progress_permille&&v.revisions.progress==0,"identical update gets new revision");
    send(R"("chamber_milli_c":{"at":0,"value":null})",0,I::observation_accepted);
    v=recheck_versioned_advisory(owner,original,id,0,5);
    check(!v.observation.chamber_milli_c&&v.revisions.chamber==0,"explicit unknown repeated invalidates old stamp");
    current=owner.view(0);
    check(current.revisions.activity==3&&current.revisions.progress==4&&current.revisions.chamber==5,"independent stamps");
    send(R"("activity":{"at":0,"value":"idle"},"progress_permille":{"at":0,"value":1001})",0,I::schema_refused);
    send(R"("activity":{"at":0,"value":"idle"},"chamber_milli_c":{"at":0,"value":100001})",0,I::observation_refused);
    v=recheck_versioned_advisory(owner,current,id,0,5);
    check(v.revisions.activity==3&&v.revisions.progress==4&&v.revisions.chamber==5,"rejected updates do not stamp");
    auto bad=current;bad.revisions.activity=0;
    check(!recheck_versioned_advisory(owner,bad,id,0,5).observation.activity,"zero revision rejected");
    bad=current;bad.revisions.activity=2;
    check(!recheck_versioned_advisory(owner,bad,id,0,5).observation.activity,"old revision rejected");
    bad=current;bad.observation.activity->value=PrinterActivity::idle;
    check(!recheck_versioned_advisory(owner,bad,id,0,5).observation.activity,"stamp alone insufficient");
    send(R"("activity":{"at":2,"value":"idle"})",2,I::observation_accepted);
    auto newer=owner.view(2);
    check(newer.revisions.activity==8&&newer.revisions.progress==4&&newer.revisions.chamber==5,"newer activity only");
    v=recheck_versioned_advisory(owner,newer,id,3,1);
    check(v.revisions.activity==8&&!v.revisions.progress&&!v.revisions.chamber,"consumer stricter age");
    v=owner.view(6);
    check(v.revisions.activity==8&&!v.revisions.progress&&!v.revisions.chamber,"owner expiry hides stamps");
    check(owner.link(1,false,6)==R::accepted&&!owner.view(6).observation.identity,"disconnect clears");
    check(owner.link(2,true,6)==R::accepted,"reconnect");
    auto previous=id;id.link=2;id.session=2;token={lane,2,2,1};
    check(owner.begin(id,10,6)==R::accepted,"new session");
    v=owner.view(6);check(!v.revisions.activity&&!v.revisions.progress&&!v.revisions.chamber,"session starts empty");
    send(R"("activity":{"at":6,"value":"printing"})",6,I::observation_accepted);
    check(!recheck_versioned_advisory(owner,original,previous,6,5).observation.identity,"old stamp not cross-session");
    current=owner.view(6);check(current.revisions.activity==1,"new session sequence");
    v=recheck_versioned_advisory(owner,current,id,10,5);
    check(!v.observation.identity&&!v.revisions.activity,"lease expiry");
    ++id.session;check(owner.begin(id,20,10)==R::accepted,"new lease");
    check(!recheck_versioned_advisory(owner,{},id,9,5).observation.identity&&owner.terminal(),"regressed clock retires");
}
}
int main(){
    for(auto lane:{Lane::http,Lane::mqtt,Lane::websocket})
        for(auto provider:{P::bambu,P::klipper,P::snapmaker,P::prusa})exercise(lane,provider);
    Owner owner(Lane::http,config(P::bambu));PrinterSession id{config(P::bambu).source,1,1};
    check(owner.link(1,true,0)==R::accepted&&owner.begin(id,10,0)==R::accepted,"upper sequence fixture");
    constexpr auto top=std::numeric_limits<std::uint64_t>::max();
    Token t{Lane::http,1,1,top};
    auto text=message(id,top,R"("activity":{"at":0,"value":"printing"})");
    auto data=std::span(reinterpret_cast<std::uint8_t const*>(text.data()),text.size());
    check(owner.start(t,data.size(),5,0)==R::accepted&&owner.fragment(t,0,data,true,0)==R::complete&&owner.ingest(t,0)==I::observation_accepted,"maximum sequence");
    check(owner.view(0).revisions.activity==top&&owner.notify(t,true,0)==R::notified,"maximum stamp");
    t.operation=1;check(owner.start(t,data.size(),5,0)==R::refused,"no sequence wrap");
    std::printf("THERMION_OFFLINE_VERSIONED_ADVISORY %u/%u\n",n-failed,n);
    return failed?1:0;
}
