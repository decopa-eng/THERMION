#pragma once
#include "fixture_abort.hpp"
#include "web_worker_channel.hpp"
#include <thread>
#include <atomic>
#include <limits>
#include <cstdlib>
#include <cstdio>
#include <algorithm>

template<class Check>
void web_worker_channel_tests(Check check){
    using namespace thm::qualification;
    WebWorkerChannel c;
    WebWorkerCommand command{};WebWorkerObservation o{};
    command.ticket=123;o.result.ticket=456;o.current=true;
    check(!c.completion_ready(0)&&!c.completion_ready(1),"empty slot has no published ticket");
    check(!c.claim(command)&&command.ticket==123,"empty claim preserves caller storage");
    check(!c.take(1,10,o)&&o.result.ticket==456&&o.current,"empty take preserves caller storage");
    std::array<std::uint8_t,3> payload{1,2,3};
    check(!c.submit(WebWorkerOp::write,0,1,9,3,payload)&&
          !c.submit(WebWorkerOp::write,1,1,9,2,payload)&&
          !c.submit(WebWorkerOp::read,1,9,9,1)&&
          !c.submit(WebWorkerOp::read,1,1,9,513),"worker rejects malformed/expired operation");
    auto ticket=c.submit(WebWorkerOp::write,7,10,20,3,payload);
    payload[0]=99;
    check(ticket==1&&!c.submit(WebWorkerOp::open,0,10,20)&&!c.take(1,10,o),
          "one occupied slot; no completion before work");
    check(!c.completion_ready(1),"queued ticket is not yet published");
    check(c.claim(command)&&command.ticket==1&&command.scope==7&&command.bytes[0]==1&&
          command.size==3&&!c.claim(command),"worker sees owned copy, exactly one claim");
    check(!c.completion_ready(1),"claimed ticket is not yet published");
    WebWorkerResult r{1,7,WebWorkerOutcome::accepted,0,2,{}};
    for(unsigned mode=0;mode<5;++mode){
        WebWorkerChannel rejected;
        const auto rejected_id=rejected.submit(WebWorkerOp::write,7,10,20,3,payload);
        if(!rejected_id||!rejected.claim(command))::thm::qualification::test_diagnostic::abort_at();
        auto invalid=r;
        if(mode==0)invalid.ticket=2;
        if(mode==1)invalid.size=4;
        if(mode==2)invalid.scope=8;
        if(mode==3)invalid.outcome=WebWorkerOutcome::released;
        if(mode==4)invalid.port=1;
        if(mode%2==0)rejected.request_stop();
        check(!rejected.complete(invalid)&&rejected.stop_state()==WebWorkerStop::uncertain&&
              rejected.completion_rejected(*rejected_id)&&!rejected.completion_rejected(*rejected_id+1)&&
              !rejected.completion_ready(*rejected_id),"invalid claimed publication is exact terminal quarantine");
        WebWorkerObservation untouched{};untouched.result.ticket=99;untouched.current=true;
        rejected.request_stop();
        check(!rejected.take(*rejected_id,11,untouched)&&untouched.result.ticket==99&&untouched.current&&
              !rejected.complete(r)&&!rejected.claim(command)&&!rejected.acknowledge_stop(true)&&
              !rejected.acknowledge_stop(false)&&!rejected.submit(WebWorkerOp::open,0,11,20)&&
              rejected.stop_state()==WebWorkerStop::uncertain,"quarantine cannot credit, release, replace or reuse");
    }
    // Concurrent STOP must not downgrade a rejected publication to requested.
    bool quarantine_race=true;
    for(unsigned i=0;i<64;++i){
        WebWorkerChannel rejected;
        auto id=rejected.submit(WebWorkerOp::write,7,10,20,3,payload);
        if(!id||!rejected.claim(command))::thm::qualification::test_diagnostic::abort_at();
        auto invalid=r;invalid.ticket=2;
        std::jthread worker([&]{if(rejected.complete(invalid))::thm::qualification::test_diagnostic::abort_at();});
        rejected.request_stop();
        // jthread joins at the end of its scope; explicitly synchronize here.
        worker.join();
        quarantine_race=quarantine_race&&rejected.stop_state()==WebWorkerStop::uncertain&&
            rejected.completion_rejected(*id)&&!rejected.acknowledge_stop(true);
    }
    check(quarantine_race,"64 concurrent rejection and STOP trials preserve terminal disposition");
    check(c.complete(r)&&!c.complete(r)&&!c.take(2,11,o),"exact completion once, stale take ignored");
    check(c.completion_ready(1)&&c.completion_ready(1)&&!c.completion_ready(0)&&
          !c.completion_ready(2)&&o.result.ticket==456&&o.current&&
          !c.submit(WebWorkerOp::open,0,11,20),"exact repeated hint neither consumes nor exposes result");
    check(c.take(1,19,o)&&o.current&&o.result.size==2&&!c.take(1,19,o),"timely committed bytes and exact consumption");
    check(!c.completion_ready(1),"consumed ticket no longer ready");
    check(c.submit(WebWorkerOp::read,7,30,40,8)==2,"slot returns only after exact take");
    check(!c.completion_ready(1)&&!c.completion_ready(2),"reused slot has no stale or queued result");
    const bool claimed=c.claim(command);
    check(claimed&&std::all_of(command.bytes.begin(),command.bytes.end(),[](auto b){return b==0;}),
          "reused command clears prior payload completely");
    check(o.result.ticket==1&&o.result.size==2&&o.current,"previous observation remains caller-owned across new claim");
    r={2,7,WebWorkerOutcome::eof,0,0,{}};
    check(claimed&&c.complete(r),"EOF disposition");
    check(c.take(2,31,o)&&o.current,"timely EOF");
    check(c.submit(WebWorkerOp::release,7,40,50)==3&&c.claim(command),"exact release request");
    r={3,7,WebWorkerOutcome::released,0,0,{}};
    check(c.complete(r),"release disposition");
    check(c.take(3,41,o)&&o.current&&o.result.outcome==WebWorkerOutcome::released,"timely exact release");
    check(c.submit(WebWorkerOp::accept,0,50,60)==4,"next accept");
    c.request_stop();
    check(c.stop_state()==WebWorkerStop::requested&&!c.acknowledge_stop(true)&&
          !c.submit(WebWorkerOp::open,0,50,60),"STOP cannot wait or overwrite queued work");
    check(c.claim(command)&&!c.acknowledge_stop(true),"STOP blocks false cleanup while working");
    r={4,0,WebWorkerOutcome::refused,0,0,{}};
    check(c.complete(r)&&c.acknowledge_stop(false),"worker publishes explicit uncertain cleanup");
    check(c.completion_ready(4)&&!c.completion_ready(3)&&c.stop_state()==WebWorkerStop::uncertain,
          "terminal diagnostic remains ready without admission or cleanup upgrade");
    const bool stopped_taken=c.take(4,51,o);
    c.request_stop();
    check(stopped_taken&&!o.current&&c.stop_state()==WebWorkerStop::uncertain&&
          !c.acknowledge_stop(true)&&!c.submit(WebWorkerOp::open,0,52,60),"STOP terminal, no reuse or upgrade");
    for(unsigned mode=0;mode<4;++mode){
        WebWorkerChannel terminal;
        auto id=terminal.submit(WebWorkerOp::write,7,10,20,3,payload);
        const bool cmd=terminal.claim(command);
        WebWorkerResult observed{1,7,mode==3?WebWorkerOutcome::uncertain:WebWorkerOutcome::accepted,0,mode==3?0U:2U,{}};
        if(!id||!cmd||!terminal.complete(observed))::thm::qualification::test_diagnostic::abort_at();
        std::optional<std::uint64_t> now=mode==0?std::optional<std::uint64_t>{20}:mode==1?std::optional<std::uint64_t>{9}:mode==2?std::nullopt:std::optional<std::uint64_t>{11};
        check(terminal.completion_ready(*id)&&terminal.stop_state()==WebWorkerStop::running,
              "hint does not infer expiry, uncertain disposition, or request STOP");
        check(terminal.take(*id,now,o)&&!o.current&&o.result.size==observed.size&&
              terminal.stop_state()==WebWorkerStop::requested&&!terminal.submit(WebWorkerOp::open,0,11,20),
              "late/regressed/missing/uncertain completion retires without hiding effects");
    }
    WebWorkerChannel exhausted(std::numeric_limits<std::uint64_t>::max()-1);
    check(exhausted.submit(WebWorkerOp::open,0,1,3)==std::numeric_limits<std::uint64_t>::max()&&
          exhausted.claim(command),"last ticket issued once");
    r={std::numeric_limits<std::uint64_t>::max(),0,WebWorkerOutcome::refused,0,0,{}};
    check(exhausted.complete(r)&&exhausted.take(r.ticket,{},o)&&
          !exhausted.submit(WebWorkerOp::open,0,1,3),"no wrap after last ticket");
    // Actual concurrent owner/worker handshake, no user data or network.
    WebWorkerChannel shared;
    std::atomic<unsigned> consumed{0};
    std::thread worker([&]{
        WebWorkerCommand q{};
        for(;;){
            if(shared.claim(q)){
                WebWorkerResult result{q.ticket,q.scope,WebWorkerOutcome::accepted,0,q.size,{}};
                result.bytes=q.bytes;
                if(q.bytes[0]==static_cast<std::uint8_t>(q.ticket))++consumed;
                if(!shared.complete(result))::thm::qualification::test_diagnostic::abort_at();
            }else if(shared.stop_state()==WebWorkerStop::requested){
                if(!shared.acknowledge_stop(true))::thm::qualification::test_diagnostic::abort_at();
                break;
            }else std::this_thread::yield();
        }
    });
    bool matched=true;
    for(unsigned i=1;i<=256;++i){
        const std::array<std::uint8_t,1> data{static_cast<std::uint8_t>(i)};
        auto id=shared.submit(WebWorkerOp::write,1,1,2,1,data);
        if(!id)::thm::qualification::test_diagnostic::abort_at();
        while(!shared.completion_ready(*id))std::this_thread::yield();
        matched=matched&&shared.completion_ready(*id)&&!shared.completion_ready(*id-1);
        const bool taken=shared.take(*id,1,o);
        matched=matched&&taken&&o.current&&o.result.ticket==*id&&o.result.bytes[0]==data[0]&&
            !shared.completion_ready(*id);
    }
    shared.request_stop();worker.join();
    check(matched&&consumed==256&&shared.stop_state()==WebWorkerStop::released,
          "real concurrent 256 handoffs and confirmed stop");
    std::printf("THERMION_WEB_WORKER_CHANNEL_HANDOFFS %u/256\n",consumed.load());
}
