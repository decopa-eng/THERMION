#include "sdk_web_worker_checks.hpp"
#include "sdk_web_worker_task.hpp"
#include "../../web_tcp_worker_checks.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <atomic>
#include <cerrno>
#include <cstring>
namespace {
using namespace thm::qualification;
using namespace thm::qualification::web_worker_test;
// Gate a genuine send result in the worker context only. The test owner
// never waits for a join or receives the worker's task/descriptor.
enum class Gate : std::uint32_t { idle, armed, returned, resume };
std::atomic<Gate> gate{Gate::idle};
constexpr std::array<std::uint8_t,4> witness{0x82,0x37,0xf2,0x4a};
ssize_t actual_send{};
}
extern "C" ssize_t __real_send(int,void const*,std::size_t,int);
extern "C" ssize_t __wrap_send(int fd,void const* data,std::size_t size,int flags){
    const auto result=__real_send(fd,data,size,flags);
    const int error=errno;
    if(gate.load(std::memory_order_acquire)==Gate::armed&&size==witness.size()&&
       (flags&MSG_DONTWAIT)&&std::memcmp(data,witness.data(),size)==0){
        if(uxTaskPriorityGet(nullptr)!=tskIDLE_PRIORITY)std::abort();
        actual_send=result;gate.store(Gate::returned,std::memory_order_release);
        const auto limit=now()+3000000;
        while(gate.load(std::memory_order_acquire)!=Gate::resume){
            if(now()>=limit)std::abort();
            vTaskDelay(1);
        }
    }
    errno=error;return result;
}
namespace thm::qualification {
unsigned sdk_web_worker_task_checks(bool owner_stop){
    using S=SdkWebWorkerState;using O=WebWorkerOutcome;
    unsigned checks=0;
    const auto check=[&](bool ok,char const* message){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_WEB_TASK_FAILURE %s\n",message);std::abort();}
        ++checks;
    };
    const auto wait=[&](auto condition){
        const auto limit=now()+3000000;
        while(!condition()){if(now()>=limit)std::abort();vTaskDelay(1);}
    };
    SdkWebWorkerOwnerPort task;
    if(!task.bind())::thm::qualification::test_diagnostic::abort_at();
    check(task.state()==S::dormant&&!task.submit(WebWorkerOp::open,0,now(),now()+3000000),
          "dormant domain cannot queue");
    check(uxTaskPriorityGet(nullptr)>tskIDLE_PRIORITY&&task.start(true,now()+3000000)&&!task.start(true,now()+3000000),
          "one-shot lower-priority start");
    wait([&]{return task.state()==S::running;});
    check(task.state()==S::running,"actual distinct low priority task entered");
    WebWorkerObservation result{};
    const auto run=[&](WebWorkerOp op,std::uint64_t scope=0){
        const auto start=now();auto ticket=task.submit(op,scope,start,start+3000000);
        if(!ticket)std::abort();
        wait([&]{return task.take(*ticket,now(),result);});
        if(!result.current)std::abort();
    };
    run(WebWorkerOp::open);const auto port=result.result.port;
    check(result.result.outcome==O::accepted&&port,"worker wake creates actual private TCP listener");
    const int peer=connect_peer(port);
    SdkWebWorkerOwnerPort rogue;
    WebWorkerObservation untouched{};untouched.result.ticket=99;untouched.current=true;
    check(!rogue.bind()&&!rogue.start(true,now()+3000000)&&
          !rogue.submit(WebWorkerOp::open,0,now(),now()+3000000)&&
          !rogue.take(1,now(),untouched)&&untouched.current&&untouched.result.ticket==99,
          "unbound second port cannot control singleton or consume result");
    rogue.request_stop();
    check(task.stop_state()==WebWorkerStop::running,"unbound STOP has no effect");
    run(WebWorkerOp::accept);const auto scope=result.result.scope;
    check(result.result.outcome==O::accepted&&scope==1,"worker wake accepts trusted scope");
    gate.store(Gate::armed,std::memory_order_release);
    const auto begin=now(),cutoff=begin+(owner_stop?3000000:1000000);
    const auto ticket=task.submit(WebWorkerOp::write,scope,begin,cutoff,witness.size(),witness);
    if(!ticket)std::abort();
    wait([&]{return gate.load(std::memory_order_acquire)==Gate::returned;});
    check(actual_send==static_cast<ssize_t>(witness.size())&&task.state()==S::running,
          "real worker send returned but deliberately not published");
    if(owner_stop)task.request_stop();
    check(task.stop_state()==(owner_stop?WebWorkerStop::requested:WebWorkerStop::running)&&
          (owner_stop||now()<cutoff)&&!task.take(*ticket,now(),result)&&
          !task.submit(WebWorkerOp::open,0,now(),now()+3000000)&&!task.start(true,now()+3000000),
          "pending write prevents reuse; owner STOP optional before worker deadline");
    auto owner=xTaskGetCurrentTaskHandle();std::uint32_t bits{};
    check(owner&&xTaskNotify(owner,1,eSetBits)==pdPASS&&xTaskNotifyWait(0,UINT32_MAX,&bits,0)==pdTRUE&&bits==1&&
          gate.load(std::memory_order_acquire)==Gate::returned,
          "actual higher priority owner notification progressed during blocked worker");
    if(!owner_stop)while(now()<cutoff)vTaskDelay(1);
    // No owner STOP or take in the deadline case until terminal state is
    // independently observed. Actual bytes may already have crossed wire.
    gate.store(Gate::resume,std::memory_order_release);
    wait([&]{return task.state()==S::released||task.state()==S::quarantined;});
    check(task.state()==S::released&&task.stop_state()==WebWorkerStop::released&&!task.retirement_stack_free_bytes(),
          "worker itself completes exact resource retirement");
    check(task.take(*ticket,now(),result)&&!result.current&&result.result.outcome==O::accepted&&
          result.result.size==witness.size(),"late send diagnostic retained but not admitted");
    std::array<std::uint8_t,4> wire{};std::size_t used{};
    while(used<wire.size()&&readable(peer)){const auto n=recv(peer,wire.data()+used,wire.size()-used,MSG_DONTWAIT);
        if(n<=0)break;
        used+=static_cast<std::size_t>(n);
    }
    check(used==wire.size()&&wire==witness&&eof(peer),"wire bytes and EOF independently observed");
    (void)close(peer);
    check(!task.start(true,now()+3000000)&&!task.submit(WebWorkerOp::open,0,now(),now()+3000000)&&
          !task.take(*ticket,now(),result),"no restart or reuse after resource acknowledgement");
    if(owner_stop)std::puts("THERMION_SDK_WEB_TASK_WITNESS priority=1 wake=1 pending_stop=1 owner_notification=1 diagnostic=1 wire=1 released=1 no_restart=1");
    else std::puts("THERMION_SDK_WEB_DEADLINE_WITNESS actual_send=1 owner_stop=0 before_take_terminal=1 diagnostic_only=1 wire=1 released=1 no_restart=1");
    return checks;
}
unsigned sdk_web_worker_launch_checks(char const* mode){
    using S=SdkWebWorkerState;
    unsigned checks=0;
    auto check=[&](bool ok,char const* message){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_WEB_LAUNCH_FAILURE %s %s\n",mode,message);std::abort();}
        ++checks;
    };
    SdkWebWorkerOwnerPort task;
    if(!task.bind())::thm::qualification::test_diagnostic::abort_at();
    check(task.state()==S::dormant&&task.stop_state()==WebWorkerStop::uncertain,
          "unstarted task is not an admitted running channel");
    if(std::strcmp(mode,"worker_launch_stop")==0){
        check(task.start(true,now()+3000000),"approved finite launch");
        // The higher-priority owner can immediately stop without giving
        // the worker a command or waiting for startup.
        task.request_stop();
        const auto limit=now()+3000000;
        while(task.state()!=S::released&&task.state()!=S::quarantined){
            if(now()>=limit)std::abort();
            vTaskDelay(1);
        }
        check(task.state()==S::released&&task.stop_state()==WebWorkerStop::released,
              "worker confirms empty resource disposition");
        check(!task.start(true,now()+3000000)&&!task.submit(WebWorkerOp::open,0,now(),now()+3000000)&&
              !task.retirement_stack_free_bytes(),"no restart, no command, no fake C3 measurement");
    }else{
        bool refused=false;
        if(std::strcmp(mode,"worker_launch_denied")==0)refused=!task.start(false,now()+3000000);
        else if(std::strcmp(mode,"worker_launch_expired")==0)refused=!task.start(true,now());
        else if(std::strcmp(mode,"worker_launch_pre_stop")==0){task.request_stop();refused=!task.start(true,now()+3000000);}
        else std::abort();
        check(refused,"invalid launch refused");
        check(task.state()==S::start_failed&&task.stop_state()==WebWorkerStop::uncertain,
              "failed startup cannot report running or released");
        check(!task.start(true,now()+3000000)&&!task.submit(WebWorkerOp::open,0,now(),now()+3000000)&&
              !task.retirement_stack_free_bytes(),"no reuse or false measurement");
    }
    return checks;
}

}
