#pragma once
#include "fixture_abort.hpp"
#include "web_async_preview.hpp"
#include "sdk_async_terminal_handoff.hpp"
#include <string>
#include <cstdlib>
namespace thm::qualification {
template<class Check> void async_preview_tests(Check check){
    using S=AsyncPreviewState;using O=WebWorkerOutcome;using Op=WebWorkerOp;using T=AsyncPreviewTicketDisposition;
    using W=SdkAsyncWorkerDisposition;
    const std::array tickets{T::none,T::pending,T::rejected,T::drained};
    const std::array<std::string_view,4> ticket_names{"none","pending","rejected","drained"};
    const std::array workers{W::pending,W::released,W::uncertain};
    const std::array<std::string_view,3> worker_names{"pending","released","uncertain"};
    for(std::size_t i=0;i<tickets.size();++i)for(std::size_t j=0;j<workers.size();++j){
        const auto report=SdkAsyncTerminalReport::format({tickets[i],workers[j],{}});
        const auto expected=std::string("THERMION_PREVIEW_TERMINAL ticket=")+std::string(ticket_names[i])+
            " worker="+std::string(worker_names[j])+" min_untouched_stack_bytes=unavailable";
        check(report&&report->text()==expected,"bounded canonical terminal reporter exact dispositions");
    }
    const auto zero=SdkAsyncTerminalReport::format({T::drained,W::released,0});
    check(zero&&zero->text()=="THERMION_PREVIEW_TERMINAL ticket=drained worker=released min_untouched_stack_bytes=0",
          "observed zero is not unavailable");
    const auto reserved=SdkAsyncTerminalReport::format({T::rejected,W::uncertain,4096});
    check(reserved&&reserved->text()=="THERMION_PREVIEW_TERMINAL ticket=rejected worker=uncertain min_untouched_stack_bytes=4096",
          "observed stack value remains not a release claim");
    check(!SdkAsyncTerminalReport::format({T::none,W::pending,1}),"live worker cannot present stack measurement");
    check(!SdkAsyncTerminalReport::format({static_cast<T>(255),W::released,{}}),"invalid ticket format refused");
    check(!SdkAsyncTerminalReport::format({T::none,static_cast<W>(255),{}}),"invalid worker format refused");
    using H=SdkAsyncCleanupHandoff;
    const auto classify=[](W worker,T ticket,bool outstanding,bool observed){
        return sdk_async_cleanup_handoff(worker,ticket,outstanding,observed);
    };
    check(classify(W::pending,T::none,false,false)==H::worker_pending,"live worker with no ticket needs progress");
    check(classify(W::pending,T::pending,true,false)==H::worker_pending,"live worker with pending exact ticket needs progress");
    check(classify(W::pending,T::drained,false,false)==H::worker_pending,"drained ticket cannot claim live worker release");
    check(classify(W::released,T::pending,true,false)==H::final_ticket_pending,"released worker still owes final exact ticket observation");
    check(classify(W::uncertain,T::rejected,true,false)==H::final_ticket_pending,"rejected publication still requires one owner observation");
    check(classify(W::released,T::pending,true,true)==H::unresolved_ticket,"unresolved exact ticket after final observation must stop polling");
    check(classify(W::uncertain,T::pending,true,true)==H::unresolved_ticket,"uncertain worker and unresolved ticket never claim release");
    check(classify(W::released,T::none,false,false)==H::released,"known terminal no-ticket release");
    check(classify(W::released,T::drained,false,true)==H::released,"known terminal drained-ticket release");
    check(classify(W::uncertain,T::none,false,false)==H::uncertain,"failed launch does not claim release");
    check(classify(W::uncertain,T::drained,false,true)==H::uncertain,"drained ticket does not prove descriptor release");
    check(classify(W::released,T::rejected,false,true)==H::uncertain,"rejection never upgrades to release");
    check(classify(W::released,T::pending,false,true)==H::unresolved_ticket,"inconsistent pending input fails closed");
    check(classify(static_cast<W>(255),T::drained,false,true)==H::uncertain,"invalid worker disposition fails closed");
    check(classify(W::released,static_cast<T>(255),false,true)==H::uncertain,"invalid ticket disposition fails closed");
    check(SdkAsyncPreviewTurnResult{SdkAsyncPreviewTurn::retired,H::worker_pending}.needs_cleanup_turn()&&
          SdkAsyncPreviewTurnResult{SdkAsyncPreviewTurn::owner_terminal,H::final_ticket_pending}.needs_cleanup_turn()&&
          !SdkAsyncPreviewTurnResult{SdkAsyncPreviewTurn::retired,H::unresolved_ticket}.needs_cleanup_turn()&&
          !SdkAsyncPreviewTurnResult{SdkAsyncPreviewTurn::retired,H::uncertain}.needs_cleanup_turn()&&
          !SdkAsyncPreviewTurnResult{SdkAsyncPreviewTurn::retired,H::released}.needs_cleanup_turn()&&
          !SdkAsyncPreviewTurnResult{}.needs_cleanup_turn()&&
          !SdkAsyncPreviewTurnResult{SdkAsyncPreviewTurn::foreign,H::worker_pending}.needs_cleanup_turn(),
          "only authorized retired worker or one final observation permits additional cleanup turn");
    WebWorkerChannel c;
    AsyncWebPreview<WebWorkerChannel> p(c,10,1000,200,100);
    WebWorkerCommand q{};
    std::uint64_t now=10;
    auto step=[&]{p.turn(now++,WebAdmission::admitted);};
    auto claim=[&](Op op){step();const bool ok=c.claim(q);if(!ok||q.op!=op)::thm::qualification::test_diagnostic::abort_at();};
    auto complete=[&](O result,std::size_t n=0,std::string_view payload={},std::uint64_t scope=0,std::uint16_t port=0){
        WebWorkerResult r{q.ticket,scope?scope:q.scope,result,port,n,{}};
        for(std::size_t i=0;i<payload.size();++i)r.bytes[i]=static_cast<std::uint8_t>(payload[i]);
        if(!c.complete(r))::thm::qualification::test_diagnostic::abort_at();
        step();
    };
    check(p.wake_cutoff()==1010&&!p.pending()&&!p.completion_ready(),"initial pure listener cutoff hint");
    claim(Op::open);check(p.observe_boundary(now++,WebAdmission::admitted)&&p.pending(),"priority boundary has no command consumption");step();check(p.pending()&&p.port()==0,"async owner returns while open pending");
    check(!p.completion_ready(),"pending claimed preview is not ready");
    const WebWorkerResult open{q.ticket,0,O::accepted,1234,0,{}};
    if(!c.complete(open))::thm::qualification::test_diagnostic::abort_at();
    check(p.completion_ready()&&p.completion_ready()&&p.pending()&&p.port()==0&&
          p.state()==S::opening,"exact completed preview hint is non-consuming and not an open grant");
    step();
    check(p.state()==S::accepting&&p.port()==1234&&!p.completion_ready(),"exact open grants private port");
    claim(Op::accept);complete(O::would_block);check(p.state()==S::accepting,"accept backpressure");
    claim(Op::accept);complete(O::accepted,0,{},5);check(p.state()==S::reading,"fresh scope accepted");
    check(p.wake_cutoff()==q.submitted+100,"accepted scope retains original idle cutoff");
    const auto peer_lifetime_cutoff=q.submitted+200;
    constexpr std::string_view req="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    claim(Op::read);complete(O::accepted,req.size(),req);check(p.state()==S::reading,"complete header still requires EOF");
    claim(Op::read);complete(O::would_block);check(p.state()==S::reading,"no premature HTTP response");
    claim(Op::read);complete(O::eof);check(p.state()==S::headers,"EOF grants canonical plan");
    std::string wire;
    claim(Op::write);wire.append(reinterpret_cast<char*>(q.bytes.data()),7);complete(O::accepted,7);
    claim(Op::write);check(std::string_view(reinterpret_cast<char*>(q.bytes.data()),q.size).starts_with("1 200"),"exact partial header suffix");
    // Zero-progress retry must preserve the exact suffix.
    auto before=q;complete(O::would_block);claim(Op::write);
    check(q.size==before.size&&q.bytes==before.bytes,"known zero header progress retries same bytes");
    wire.append(reinterpret_cast<char*>(q.bytes.data()),q.size);complete(O::accepted,q.size);
    check(p.state()==S::body&&p.acknowledged()==0&&wire.starts_with("HTTP/1.1 200"),"full header before body");
    std::string body;
    bool body_clock_exact=true;
    while(p.state()==S::body){
        claim(Op::write);auto n=std::min(q.size,std::size_t{127});
        body.append(reinterpret_cast<char*>(q.bytes.data()),n);complete(O::accepted,n);
        // Every acknowledged body write renews idle only from submission;
        // neither the absolute peer lifetime nor listener lifetime moves.
        body_clock_exact=body_clock_exact&&p.wake_cutoff()==std::min({q.submitted+100,peer_lifetime_cutoff,std::uint64_t{1010}});
    }
    check(body_clock_exact,"positive body credit uses original command time and absolute caps");
    auto asset=web_asset_representation().body;
    check(body.size()==asset.size()&&std::equal(asset.begin(),asset.end(),body.begin(),[](auto a,auto b){return a==static_cast<std::uint8_t>(b);}),"partial writes preserve immutable representation");
    check(p.acknowledged()==asset.size()&&p.completed()==0,"bytes not release witness");
    claim(Op::release);complete(O::released);check(p.completed()==1&&p.state()==S::accepting,"exact release counted once");
    claim(Op::accept);complete(O::accepted,0,{},6);
    constexpr std::string_view head="HEAD / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    claim(Op::read);complete(O::accepted,head.size(),head);claim(Op::read);complete(O::eof);
    claim(Op::write);complete(O::accepted,q.size);
    check(p.state()==S::releasing&&p.acknowledged()==0,"HEAD sends no body");
    claim(Op::release);complete(O::released);check(p.completed()==2,"second distinct generation release");
    claim(Op::accept);complete(O::accepted,0,{},7);
    claim(Op::read);complete(O::accepted,req.size(),req);
    claim(Op::read);complete(O::accepted,1,"!");
    check(p.state()==S::releasing,"trailing byte rejected before response");
    claim(Op::release);complete(O::released);check(p.completed()==2,"malformed scope not counted");
    claim(Op::accept);p.turn(now++,WebAdmission::denied);
    check(!p.wake_cutoff(),"stopped preview cannot supply live wake");
    check(p.state()==S::stopped&&p.pending()&&c.stop_state()==WebWorkerStop::requested,"revocation while pending requests STOP without waiting");
    check(p.terminal_ticket()==T::pending,"STOP with outstanding ticket reports pending");
    const WebWorkerResult late{q.ticket,8,O::accepted,0,0,{}};
    if(!c.complete(late))::thm::qualification::test_diagnostic::abort_at();
    check(p.completion_ready()&&p.pending()&&p.port()==0&&p.completed()==2&&
          p.state()==S::stopped,"stopped preview reports only ready diagnostic");
    check(p.terminal_ticket()==T::pending&&p.pending(),"ready diagnostic snapshot never drains ticket");
    step();
    check(p.state()==S::stopped&&!p.pending()&&!p.completion_ready()&&p.port()==0&&p.completed()==2,"late accept never becomes active");
    check(p.terminal_ticket()==T::drained,"exact stale observation distinguished from rejection");
    check(c.acknowledge_stop(true)&&p.cleanup()==WebWorkerStop::released,"resource release distinct from STOP");
    for(unsigned mode=0;mode<3;++mode){
        WebWorkerChannel channel;AsyncWebPreview<WebWorkerChannel> other(channel,10,100,9,4);
        WebWorkerCommand cmd{};
        const auto do_result=[&](std::uint64_t t,Op op,O outcome,std::uint64_t scope,std::uint16_t port,std::string_view body={}){
            other.turn(t,WebAdmission::admitted);
            if(!channel.claim(cmd)||cmd.op!=op)::thm::qualification::test_diagnostic::abort_at();
            WebWorkerResult r{cmd.ticket,scope,outcome,port,body.size(),{}};
            std::copy(body.begin(),body.end(),r.bytes.begin());
            if(!channel.complete(r))::thm::qualification::test_diagnostic::abort_at();
            other.turn(t+1,WebAdmission::admitted);
        };
        do_result(10,Op::open,O::accepted,0,1234);
        do_result(12,Op::accept,O::accepted,1,0);
        if(mode==0){
            other.turn(16,WebAdmission::admitted); // original accept epoch + idle, not observation + idle
            check(other.state()==S::stopped&&!other.pending(),"accepted peer cannot renew original idle epoch");
        }else{
            other.turn(14,WebAdmission::admitted);
            if(!channel.claim(cmd)||cmd.op!=Op::read)::thm::qualification::test_diagnostic::abort_at();
            WebWorkerResult r{cmd.ticket,1,O::accepted,0,req.size(),{}};
            std::copy(req.begin(),req.end(),r.bytes.begin());if(!channel.complete(r))::thm::qualification::test_diagnostic::abort_at();
            other.turn(15,WebAdmission::admitted);
            if(mode==1)other.turn(16,WebAdmission::admitted);
            else other.turn(15,WebAdmission::denied);
            check(other.state()==S::stopped&&!other.pending()&&other.acknowledged()==0,"request bytes cannot refresh idle or override admission");
        }
    }
    for(unsigned mode=0;mode<4;++mode){
        WebWorkerChannel channel;AsyncWebPreview<WebWorkerChannel> other(channel,10,20,5,4);
        other.turn(10,WebAdmission::admitted);WebWorkerCommand cmd{};
        if(!channel.claim(cmd))::thm::qualification::test_diagnostic::abort_at();
        WebWorkerResult result{cmd.ticket,0,O::accepted,1234,0,{}};
        if(!channel.complete(result))::thm::qualification::test_diagnostic::abort_at();
        check(other.completion_ready()&&other.port()==0&&other.pending(),"ready never admits unobserved open");
        std::optional<std::uint64_t> stamp=mode==0?std::nullopt:mode==1?std::optional<std::uint64_t>{9}:mode==2?std::optional<std::uint64_t>{30}:std::optional<std::uint64_t>{11};
        other.turn(stamp,mode==3?WebAdmission::denied:WebAdmission::admitted);
        check(other.state()==S::stopped&&other.port()==0&&other.completion_ready()&&channel.stop_state()==WebWorkerStop::requested,"missing reversed expired or revoked observation fails closed");
        other.turn(12,WebAdmission::admitted);
        check(!other.pending()&&!other.completion_ready()&&other.state()==S::stopped,"diagnostic drain cannot restart");
    }
    for(unsigned mode=0;mode<2;++mode){
        WebWorkerChannel channel;AsyncWebPreview<WebWorkerChannel> other(channel,10,1000,200,100);
        WebWorkerCommand cmd{};std::uint64_t tick=10;
        auto issue=[&](Op op){
            other.turn(tick++,WebAdmission::admitted);
            if(!channel.claim(cmd)||cmd.op!=op)::thm::qualification::test_diagnostic::abort_at();
        };
        auto publish=[&](O outcome,std::uint64_t scope,std::uint16_t port,std::size_t n,std::string_view data={}){
            WebWorkerResult r{cmd.ticket,scope,outcome,port,n,{}};
            std::copy(data.begin(),data.end(),r.bytes.begin());
            if(!channel.complete(r))::thm::qualification::test_diagnostic::abort_at();
            other.turn(tick++,WebAdmission::admitted);
        };
        issue(Op::open);publish(O::accepted,0,1234,0);
        issue(Op::accept);publish(O::accepted,1,0,0);
        issue(Op::read);publish(O::accepted,1,0,req.size(),req);
        issue(Op::read);publish(O::eof,1,0,0);
        issue(Op::write);publish(O::accepted,1,0,cmd.size);
        issue(Op::write);publish(O::accepted,1,0,1);
        issue(Op::write);
        if(mode==1)other.stop();
        WebWorkerResult invalid{cmd.ticket+1,1,O::accepted,0,cmd.size,{}};
        check(!channel.complete(invalid)&&other.pending()&&other.completion_rejected()&&
              !other.completion_ready()&&other.acknowledged()==1&&other.completed()==0,
              "rejected body publication has no current or stale byte credit");
        if(mode==0){
            check(!other.observe_boundary(tick++,WebAdmission::admitted)&&
                  other.state()==S::stopped&&other.pending(),"priority quarantine boundary cannot consume");
        }
        check(other.terminal_ticket()==T::rejected&&other.pending(),"exact rejection visible without consuming");
        other.turn(tick++,WebAdmission::admitted);
        other.turn(tick++,WebAdmission::admitted);
        check(other.terminal_ticket()==T::rejected&&!other.pending(),"rejection retained after diagnostic drain");
        check(!other.pending()&&!other.completion_rejected()&&!other.completion_ready()&&
              other.state()==S::stopped&&other.port()==0&&other.acknowledged()==1&&
              other.completed()==0&&other.cleanup()==WebWorkerStop::uncertain&&
              !channel.submit(Op::open,0,tick,tick+1),
              "terminal exact rejection drains ticket without admission or resource release");
    }

}
}
