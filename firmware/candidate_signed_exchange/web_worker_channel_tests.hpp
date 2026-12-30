#pragma once
#include "web_worker_channel.hpp"
#include <thread>
#include <atomic>
#include <limits>
#include <cstdlib>
#include <cstdio>

template<class Check>
void web_worker_channel_tests(Check check){
    using namespace thm::qualification;
    WebWorkerChannel c;
    std::array<std::uint8_t,3> payload{1,2,3};
    check(!c.submit(WebWorkerOp::write,0,1,9,3,payload)&&
          !c.submit(WebWorkerOp::write,1,1,9,2,payload)&&
          !c.submit(WebWorkerOp::read,1,9,9,1)&&
          !c.submit(WebWorkerOp::read,1,1,9,513),"worker rejects malformed/expired operation");
    auto ticket=c.submit(WebWorkerOp::write,7,10,20,3,payload);
    payload[0]=99;
    check(ticket==1&&!c.submit(WebWorkerOp::open,0,10,20)&&!c.take(1,10),
          "one occupied slot; no completion before work");
    auto command=c.claim();
    check(command&&command->ticket==1&&command->scope==7&&command->bytes[0]==1&&
          command->size==3&&!c.claim(),"worker sees owned copy, exactly one claim");
    WebWorkerResult r{2,7,WebWorkerOutcome::accepted,0,2,{}};
    check(!c.complete(r),"wrong completion ticket refused");
    r.ticket=1;r.size=4;
    check(!c.complete(r),"oversize result refused");
    r.size=2;r.scope=8;
    check(!c.complete(r),"foreign scope refused");
    r.scope=7;
    check(c.complete(r)&&!c.complete(r)&&!c.take(2,11),"exact completion once, stale take ignored");
    auto o=c.take(1,19);
    check(o&&o->current&&o->result.size==2&&!c.take(1,19),"timely committed bytes and exact consumption");
    check(c.submit(WebWorkerOp::read,7,30,40,8)==2,"slot returns only after exact take");
    command=c.claim();
    r={2,7,WebWorkerOutcome::eof,0,0,{}};
    check(command&&c.complete(r),"EOF disposition");
    o=c.take(2,31);
    check(o&&o->current,"timely EOF");
    check(c.submit(WebWorkerOp::release,7,40,50)==3&&c.claim().has_value(),"exact release request");
    r={3,7,WebWorkerOutcome::released,0,0,{}};
    check(c.complete(r),"release disposition");
    o=c.take(3,41);
    check(o&&o->current&&o->result.outcome==WebWorkerOutcome::released,"timely exact release");
    check(c.submit(WebWorkerOp::accept,0,50,60)==4,"next accept");
    c.request_stop();
    check(c.stop_state()==WebWorkerStop::requested&&!c.acknowledge_stop(true)&&
          !c.submit(WebWorkerOp::open,0,50,60),"STOP cannot wait or overwrite queued work");
    check(c.claim().has_value()&&!c.acknowledge_stop(true),"STOP blocks false cleanup while working");
    r={4,0,WebWorkerOutcome::refused,0,0,{}};
    check(c.complete(r)&&c.acknowledge_stop(false),"worker publishes explicit uncertain cleanup");
    o=c.take(4,51);
    c.request_stop();
    check(o&&!o->current&&c.stop_state()==WebWorkerStop::uncertain&&
          !c.acknowledge_stop(true)&&!c.submit(WebWorkerOp::open,0,52,60),"STOP terminal, no reuse or upgrade");
    for(unsigned mode=0;mode<4;++mode){
        WebWorkerChannel terminal;
        auto id=terminal.submit(WebWorkerOp::write,7,10,20,3,payload);
        auto cmd=terminal.claim();
        WebWorkerResult observed{1,7,mode==3?WebWorkerOutcome::uncertain:WebWorkerOutcome::accepted,0,mode==3?0U:2U,{}};
        if(!id||!cmd||!terminal.complete(observed))std::abort();
        std::optional<std::uint64_t> now=mode==0?std::optional<std::uint64_t>{20}:mode==1?std::optional<std::uint64_t>{9}:mode==2?std::nullopt:std::optional<std::uint64_t>{11};
        auto result=terminal.take(*id,now);
        check(result&&!result->current&&result->result.size==observed.size&&
              terminal.stop_state()==WebWorkerStop::requested&&!terminal.submit(WebWorkerOp::open,0,11,20),
              "late/regressed/missing/uncertain completion retires without hiding effects");
    }
    WebWorkerChannel exhausted(std::numeric_limits<std::uint64_t>::max()-1);
    check(exhausted.submit(WebWorkerOp::open,0,1,3)==std::numeric_limits<std::uint64_t>::max()&&
          exhausted.claim().has_value(),"last ticket issued once");
    r={std::numeric_limits<std::uint64_t>::max(),0,WebWorkerOutcome::refused,0,0,{}};
    check(exhausted.complete(r)&&exhausted.take(r.ticket,{}).has_value()&&
          !exhausted.submit(WebWorkerOp::open,0,1,3),"no wrap after last ticket");
    // Actual concurrent owner/worker handshake, no user data or network.
    WebWorkerChannel shared;
    std::atomic<unsigned> consumed{0};
    std::thread worker([&]{
        for(;;){
            if(auto q=shared.claim()){
                WebWorkerResult result{q->ticket,q->scope,WebWorkerOutcome::accepted,0,q->size,{}};
                result.bytes=q->bytes;
                if(q->bytes[0]==static_cast<std::uint8_t>(q->ticket))++consumed;
                if(!shared.complete(result))std::abort();
            }else if(shared.stop_state()==WebWorkerStop::requested){
                if(!shared.acknowledge_stop(true))std::abort();
                break;
            }else std::this_thread::yield();
        }
    });
    bool matched=true;
    for(unsigned i=1;i<=256;++i){
        const std::array<std::uint8_t,1> data{static_cast<std::uint8_t>(i)};
        auto id=shared.submit(WebWorkerOp::write,1,1,2,1,data);
        if(!id)std::abort();
        while(!(o=shared.take(*id,1)))std::this_thread::yield();
        matched=matched&&o->current&&o->result.ticket==*id&&o->result.bytes[0]==data[0];
    }
    shared.request_stop();worker.join();
    check(matched&&consumed==256&&shared.stop_state()==WebWorkerStop::released,
          "real concurrent 256 handoffs and confirmed stop");
    std::printf("THERMION_WEB_WORKER_CHANNEL_HANDOFFS %u/256\n",consumed.load());
}
