#pragma once
// Shared original POSIX/SDK Linux qualification fixture; never target-run.
#include "fixture_abort.hpp"
#include "web_tcp_worker.hpp"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <poll.h>
#include <unistd.h>
#include <cstdlib>
#include <cstdio>
#include <chrono>
#include <thread>
#include <algorithm>
namespace thm::qualification::web_worker_test {
inline std::uint64_t now(){
    auto const t=platform_monotonic_tick();if(!t)::thm::qualification::test_diagnostic::abort_at();return *t;
}
inline int connect_peer(std::uint16_t port){
    int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(port);
    if(fd<0||connect(fd,reinterpret_cast<sockaddr*>(&a),sizeof(a))!=0)::thm::qualification::test_diagnostic::abort_at();
    return fd;
}
inline bool readable(int fd,int ms=1000){
    pollfd p{fd,POLLIN,0};return poll(&p,1,ms)==1;
}
inline bool eof(int fd){
    char c{};return readable(fd)&&recv(fd,&c,1,MSG_DONTWAIT)==0;
}
template<class Check,class Pump>
void exchange(WebWorkerChannel& channel,Check check,Pump pump){
    using O=WebWorkerOutcome;
    const auto run=[&](WebWorkerOp op,std::uint64_t scope=0,std::size_t size=0,
                       std::span<std::uint8_t const> data={}) {
        const auto start=now(),cutoff=start+3000000;
        auto ticket=channel.submit(op,scope,start,cutoff,size,data);
        if(!ticket)::thm::qualification::test_diagnostic::abort_at();
        WebWorkerObservation r{};
        for(;;){
            pump();
            if(channel.take(*ticket,now(),r)){if(!r.current)::thm::qualification::test_diagnostic::abort_at();return r.result;}
            if(now()>=cutoff)::thm::qualification::test_diagnostic::abort_at();
        }
    };
    auto r=run(WebWorkerOp::read,1,1);
    check(r.outcome==O::refused,"unminted peer scope refused");
    r=run(WebWorkerOp::open);
    check(r.outcome==O::accepted&&r.port!=0&&r.scope==0,"private loopback TCP listener created");
    const auto port=r.port;
    if(!port)::thm::qualification::test_diagnostic::abort_at();
    check(run(WebWorkerOp::open).outcome==O::refused,"listener cannot be reopened");
    check(run(WebWorkerOp::accept).outcome==O::would_block,"empty real accept classified");
    int a=connect_peer(port);
    r=run(WebWorkerOp::accept);
    const auto first=r.scope;
    check(r.outcome==O::accepted&&first==1,"accepted exact first TCP lineage");
    if(!first)::thm::qualification::test_diagnostic::abort_at();
    check(run(WebWorkerOp::accept).outcome==O::refused,"sole peer owner not overwritten");
    check(run(WebWorkerOp::read,first,32).outcome==O::would_block,"empty real read classified");
    const std::array<std::uint8_t,4> data{21,42,63,84};
    check(run(WebWorkerOp::write,first+1,data.size(),data).outcome==O::refused&&
          !readable(a,0),"unminted write cannot reach wire");
    if(send(a,data.data(),data.size(),MSG_NOSIGNAL)!=static_cast<ssize_t>(data.size()))::thm::qualification::test_diagnostic::abort_at();
    // Small loopback payload is available; still allow actual TCP fragmentation.
    std::array<std::uint8_t,4> observed{};std::size_t count{};bool clean_tail=true;
    for(unsigned i=0;i<64&&count<data.size();++i){
        r=run(WebWorkerOp::read,first,data.size()-count);
        if(r.outcome==O::accepted){
            for(std::size_t j=0;j<r.size;++j)observed[count+j]=r.bytes[j];
            for(std::size_t j=r.size;j<r.bytes.size();++j)clean_tail=clean_tail&&r.bytes[j]==0;
            count+=r.size;
        }
        else if(r.outcome!=O::would_block)::thm::qualification::test_diagnostic::abort_at();
        else std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    check(count==data.size()&&observed==data,"actual accepted read bytes");
    check(clean_tail,"actual read result never exposes stale tail bytes");
    r=run(WebWorkerOp::write,first,data.size(),data);
    check(std::all_of(r.bytes.begin(),r.bytes.end(),[](auto b){return b==0;}),
          "same result slot clears previous read bytes on write");
    std::array<std::uint8_t,4> wire{};std::size_t read{};
    while(read<r.size&&readable(a)){
        auto got=recv(a,wire.data()+read,r.size-read,MSG_DONTWAIT);
        if(got<=0)break;
        read+=static_cast<std::size_t>(got);
    }
    check(r.outcome==O::accepted&&r.size==data.size()&&read==data.size()&&wire==data,
          "actual accepted local send and observed peer bytes");
    if(shutdown(a,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
    for(unsigned i=0;i<64;++i){
        r=run(WebWorkerOp::read,first,1);
        if(r.outcome!=O::would_block)break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    check(r.outcome==O::eof,"peer half-close is EOF, not would-block");
    r=run(WebWorkerOp::release,first);
    check(r.outcome==O::released&&eof(a),"exact descriptor release and separate EOF witness");
    (void)close(a);
    int b=connect_peer(port);
    r=run(WebWorkerOp::accept);
    check(r.outcome==O::accepted&&r.scope==first+1,"fresh peer cannot reuse prior scope");
    const auto second=r.scope;if(!second)::thm::qualification::test_diagnostic::abort_at();
    check(run(WebWorkerOp::release,first).outcome==O::refused,"stale release cannot close fresh peer");
    r=run(WebWorkerOp::write,second,1,std::span(data).first(1));
    std::uint8_t v{};
    check(r.outcome==O::accepted&&r.size==1&&readable(b)&&recv(b,&v,1,MSG_DONTWAIT)==1&&v==data[0],
          "fresh exact scope remains live after stale release");
    channel.request_stop();
    const auto limit=now()+3000000;
    while(channel.stop_state()==WebWorkerStop::requested){pump();if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();}
    check(channel.stop_state()==WebWorkerStop::released&&eof(b)&&
          !channel.submit(WebWorkerOp::open,0,now(),now()+3000000),
          "STOP releases private listener and peer, no rearm");
    (void)close(b);
}
template<class Check>
void serial(Check check){
    WebWorkerChannel channel;WebTcpWorker worker(channel);
    exchange(channel,check,[&](){(void)worker.turn();});
    // Actual queued work is not dispatched after its original budget.
    WebWorkerChannel late;WebTcpWorker expired(late);
    const auto start=now();auto id=late.submit(WebWorkerOp::open,0,start,start+1000);
    if(!id)::thm::qualification::test_diagnostic::abort_at();
    while(now()<start+1000)std::this_thread::yield();
    const bool expiry_terminal=expired.turn();
    check(expiry_terminal&&late.stop_state()==WebWorkerStop::released&&late.completion_ready(*id)&&
          !late.submit(WebWorkerOp::open,0,now(),now()+3000000),
          "expired worker retires before owner consumes or requests STOP");
    // Even a supplied owner sample that looks timely cannot promote an
    // independently late worker observation.
    WebWorkerObservation r{};
    check(late.take(*id,start,r)&&!r.current&&r.result.outcome==WebWorkerOutcome::refused&&r.result.port==0&&
          late.stop_state()==WebWorkerStop::released,"expired queued open refused by worker clock");
    late.request_stop();
    check(expired.turn()&&late.stop_state()==WebWorkerStop::released&&!late.completion_ready(*id)&&
          !late.acknowledge_stop(false),"owner STOP cannot downgrade autonomous terminal release");
    WebWorkerChannel stopped;WebTcpWorker pending(stopped);
    const auto t=now();id=stopped.submit(WebWorkerOp::open,0,t,t+3000000);
    stopped.request_stop();
    check(id&&stopped.stop_state()==WebWorkerStop::requested&&!stopped.take(*id,t,r),
          "owner STOP does not wait for queued worker");
    const auto terminal=pending.turn();
    check(terminal&&stopped.take(*id,now(),r)&&!r.current&&r.result.port==0&&
          stopped.stop_state()==WebWorkerStop::released,"queued open refused and worker cleanup confirmed");
}
template<class Check>
void threaded(Check check){
    WebWorkerChannel channel;
    std::thread worker([&]{
        WebTcpWorker backend(channel);
        while(!backend.turn())std::this_thread::yield();
    });
    exchange(channel,check,[]{std::this_thread::yield();});
    worker.join(); // test only, after exact stop acknowledgement
}
// Exercise the idle-turn/STOP publication race repeatedly without
// opening a listener. A worker that exits on a second, inconsistent STOP
// read leaves the channel requested, despite having returned terminal.
template<class Check>
void stop_race(Check check){
    constexpr unsigned trials=512;
    unsigned acknowledged=0;
    for(unsigned i=0;i<trials;++i){
        WebWorkerChannel channel;
        std::atomic<bool> entered{false},exited{false};
        std::thread worker([&]{
            WebTcpWorker backend(channel);
            entered.store(true,std::memory_order_release);
            while(!backend.turn())std::this_thread::yield();
            exited.store(true,std::memory_order_release);
        });
        const auto limit=now()+3000000;
        while(!entered.load(std::memory_order_acquire)){
            if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
            std::this_thread::yield();
        }
        channel.request_stop();
        while(!exited.load(std::memory_order_acquire)){
            if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
            std::this_thread::yield();
        }
        worker.join();
        if(channel.stop_state()==WebWorkerStop::released)++acknowledged;
    }
    check(acknowledged==trials,"concurrent idle STOP always has terminal acknowledgement");
    std::printf("THERMION_WEB_WORKER_STOP_RACE %u/%u\n",acknowledged,trials);
}
}
