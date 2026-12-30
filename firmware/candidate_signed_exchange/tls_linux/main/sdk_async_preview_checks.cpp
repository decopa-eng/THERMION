#include "sdk_async_preview_checks.hpp"
#include "sdk_async_preview_owner.hpp"
#include "sdk_web_worker_task.hpp"
#include "web_async_preview.hpp"
#include "selected_runtime.hpp"
#include "sdk_network_owner_loop.hpp"
#include "../../web_tcp_worker_checks.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <string>
namespace thm::qualification {
unsigned sdk_async_preview_checks(bool owner_stop){
    using namespace thm::candidate;
    using namespace web_worker_test;
    using S=AsyncPreviewState;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_PREVIEW_FAILURE %s\n",label);std::abort();}++n;
    };
    static SelectedRuntimeRoot root;
    auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},[&](char const* report) noexcept {
        return selected_runtime_publish(root,report);
    });
    check(boot==SelectedBootStatus::ready&&root.thermal_denial_observed()&&
        root.local_web_preview(true,WebMethod::head,false,{}).status()==200,"selected root supplies negative physical and local preview gate");
    auto& worker=SdkWebWorkerTask::instance();
    static SdkAsyncPreviewDomain domain(root,loop,now(),10000000,3000000,2000000);
    auto const& preview=domain.preview();
    check(domain.arm(true,now()+3000000),"distinct SDK worker armed from live local root");
    bool allowed=true,retired=false;
    unsigned priority_turns=0;
    auto turn=[&]{
        auto result=domain.advance([&]() noexcept {return allowed;},[&](char const* report) noexcept {
            return selected_runtime_publish(root,report);
        });
        retired=result==SdkAsyncPreviewTurn::retired;
        if(result==SdkAsyncPreviewTurn::priority)++priority_turns;
    };
    auto until=[&](auto condition){
        const auto limit=now()+3000000;
        while(!condition()){
            turn();if(now()>=limit||retired)std::abort();
        }
    };
    until([&]{return preview.port()!=0;});
    check(preview.state()==S::accepting,"worker-owned private listener composed");
    if(owner_stop){
        int peer=connect_peer(preview.port());
        until([&]{return preview.state()==S::reading;});
        until([&]{return preview.pending();});
        check(preview.pending(),"actual read pending before priority STOP");
        check(signal_owner_stop(owner),"actual local STOP notification queued");
        turn();
        check(retired&&preview.state()==S::stopped&&preview.pending()&&preview.port()==0,
              "owner STOP retires without consuming pending worker result");
        const auto limit=now()+3000000;
        while(worker.state()!=SdkWebWorkerState::released){
            turn();if(now()>=limit)std::abort();
            vTaskDelay(1);
        }
        turn();
        check(preview.cleanup()==WebWorkerStop::released&&!preview.pending()&&eof(peer),
              "retired bridge drains diagnostic only and worker releases peer");
        (void)close(peer);
        check(!worker.start(true,now()+3000000)&&preview.completed()==0,"STOP cannot restart or credit request");
        std::puts("THERMION_SDK_ASYNC_OWNER_STOP_WITNESS priority=1 pending=1 diagnostic_only=1 released=1 no_restart=1");
        return n;
    }
    auto request=[&](int fd,std::string_view wire){
        const auto sent=send(fd,wire.data(),wire.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
        if(sent!=static_cast<ssize_t>(wire.size()))std::abort();
    };
    auto receive=[&](int fd){
        std::string result;
        const auto limit=now()+3000000;
        for(;;){
            turn();char bytes[512]{};
            const auto got=recv(fd,bytes,sizeof(bytes),MSG_DONTWAIT);
            if(got==0)break;
            if(got>0){result.append(bytes,static_cast<std::size_t>(got));if(result.size()>4096)std::abort();}
            else if(errno!=EAGAIN&&errno!=EWOULDBLOCK)std::abort();
            if(now()>=limit||retired)std::abort();
        }
        return result;
    };
    constexpr std::string_view get="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    constexpr std::string_view head="HEAD / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    auto expected=[&](WebMethod method){
        auto plan=root.local_web_preview(true,method,true,"gzip");
        std::array<char,web_wire_scratch_capacity> header{};
        const auto size=write_web_preview_header(plan,header);
        std::string result(header.data(),size);
        if(plan.send_body()){
            auto bytes=web_asset_representation().body;
            result.append(reinterpret_cast<char const*>(bytes.data()),bytes.size());
        }
        return result;
    };
    int peer=connect_peer(preview.port());request(peer,get);
    until([&]{return preview.state()==S::reading;});
    const auto hold=now()+50000;
    while(now()<hold){turn();}
    char probe{};
    check(recv(peer,&probe,1,MSG_DONTWAIT)<0&&(errno==EAGAIN||errno==EWOULDBLOCK)&&preview.completed()==0,"no pre-EOF response over actual TCP");
    check(shutdown(peer,SHUT_WR)==0,"EOF request witness");
    check(receive(peer)==expected(WebMethod::get),"actual GET exact gzip and headers");
    until([&]{return preview.completed()==1;});
    check(preview.acknowledged()==web_asset_representation().body.size(),"GET exact local credit after peer release");
    (void)close(peer);
    peer=connect_peer(preview.port());request(peer,head);
    check(shutdown(peer,SHUT_WR)==0&&receive(peer)==expected(WebMethod::head),"HEAD wire contains no representation body");
    until([&]{return preview.completed()==2;});
    check(preview.acknowledged()==0,"HEAD credit zero and distinct release");
    (void)close(peer);
    peer=connect_peer(preview.port());request(peer,get);request(peer,"!");
    check(shutdown(peer,SHUT_WR)==0&&receive(peer).empty(),"trailing bytes rejected over TCP");
    until([&]{return preview.state()==S::accepting;});
    check(preview.completed()==2,"invalid request never credited");
    (void)close(peer);
    peer=connect_peer(preview.port());
    until([&]{return preview.state()==S::reading;});
    // Queue an owner signal while the worker owns all descriptors. Process
    // the notification first and then revoke; no new HTTP admission.
    until([&]{return preview.pending();});
    check(preview.pending(),"read command pending before owner notification");
    const auto before=priority_turns;
    check(xTaskNotify(owner,owner_work_bit,eSetBits)==pdPASS,"owner work signal queued");
    turn();
    check(priority_turns>before&&preview.state()==S::reading&&preview.pending(),"priority owner work preempts preview turn");
    allowed=false;turn();
    check(preview.state()==S::stopped&&preview.port()==0&&worker.stop_state()!=WebWorkerStop::running,"admission revoke requests nonjoining retirement");
    const auto until_release=now()+3000000;
    while(worker.state()!=SdkWebWorkerState::released){
        (void)domain.turn(false,[&](char const* report) noexcept {return selected_runtime_publish(root,report);});
        if(now()>=until_release)std::abort();
        vTaskDelay(1);
    }
    check(preview.cleanup()==WebWorkerStop::released&&eof(peer),"worker-owned peer and listener retirement");
    (void)close(peer);
    check(!worker.start(true,now()+3000000)&&preview.completed()==2,"domain not reusable after stop");
    std::puts("THERMION_SDK_ASYNC_PREVIEW_WITNESS canonical_get=1 canonical_head=1 eof=1 trailing_refused=1 owner_priority=1 revoked=1 released=1");
    return n;
}
unsigned sdk_async_preview_startup_checks(bool approved){
    using namespace thm::candidate;
    using namespace web_worker_test;
    using S=SdkWebWorkerState;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_STARTUP_FAILURE %s\n",label);std::abort();}
        ++n;
    };
    static SelectedRuntimeRoot root;
    auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    auto present=[&](char const* report) noexcept {return selected_runtime_publish(root,report);};
    const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},present);
    check(boot==SelectedBootStatus::ready,"actual selected root boot");
    auto& worker=SdkWebWorkerTask::instance();
    static SdkAsyncPreviewDomain domain(root,loop,now(),10000000,3000000,2000000);
    auto const& preview=domain.preview();
    check(domain.arm(approved,now()+3000000)==approved,"boot-only local approval");
    check(!preview.pending()&&preview.port()==0,"boot arm opens no listener or command");
    if(approved){
        // A real owner work notification must win before the first preview
        // command. Revocation is evaluated even on that priority turn.
        if(xTaskNotify(owner,owner_work_bit,eSetBits)!=pdPASS)std::abort();
        const auto turn=domain.turn(false,present);
        const auto limit=now()+3000000;
        while(worker.state()!=S::released&&worker.state()!=S::quarantined){
            if(now()>=limit)std::abort();
            (void)domain.turn(false,present);vTaskDelay(1);
        }
        check(turn==SdkAsyncPreviewTurn::retired&&worker.state()==S::released&&
              preview.state()==AsyncPreviewState::stopped&&!preview.pending()&&preview.port()==0&&
              preview.cleanup()==WebWorkerStop::released,"startup revoked before first command, worker confirms release");
    }else{
        check(worker.state()==S::start_failed&&preview.state()==AsyncPreviewState::stopped&&
              preview.cleanup()==WebWorkerStop::uncertain,"denied startup never creates task or claims release");
    }
    check(!domain.arm(true,now()+3000000)&&!worker.start(true,now()+3000000)&&
          preview.completed()==0&&!worker.retirement_stack_free_bytes(),"one shot, no fake target measurement");
    return n;
}

unsigned sdk_async_preview_wake_checks(){
    using namespace web_worker_test;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_WAKE_FAILURE %s\n",label);std::abort();}
        ++n;
    };
    static SelectedRuntimeRoot root,foreign_root;
    const auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    auto present=[&](char const* report) noexcept {return selected_runtime_publish(root,report);};
    const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},present);
    check(boot==SelectedBootStatus::ready&&loop.owns_current(root)&&
          !loop.owns_current(foreign_root),"actual owner and root binding");
    auto& worker=SdkWebWorkerTask::instance();
    static SdkAsyncPreviewDomain domain(root,loop,now(),10000000,3000000,2000000);
    struct ForeignAttempt {
        SdkAsyncPreviewDomain<SelectedRuntimeRoot>& target;
        std::atomic<unsigned> result{0};
    };
    static ForeignAttempt attempt{domain};
    const auto foreign=[](void* opaque){
        auto& a=*static_cast<ForeignAttempt*>(opaque);
        const bool arm=a.target.arm(true,now()+3000000);
        const auto turn=a.target.turn(true,[](char const*) noexcept {std::abort();return false;});
        a.result.store(!arm&&turn==SdkAsyncPreviewTurn::foreign?1U:2U,std::memory_order_release);
        vTaskDelete(nullptr);
    };
    if(xTaskCreate(foreign,"thm-q-foreign",4096,&attempt,tskIDLE_PRIORITY,nullptr)!=pdPASS)std::abort();
    const auto foreign_limit=now()+3000000;
    while(!attempt.result.load(std::memory_order_acquire)){
        if(now()>=foreign_limit)std::abort();
        vTaskDelay(1);
    }
    check(attempt.result.load(std::memory_order_acquire)==1&&worker.state()==SdkWebWorkerState::dormant&&
          !domain.preview().pending()&&domain.preview().port()==0,"foreign SDK task cannot arm or turn owner");
    const auto launch=now()+3000000;
    check(domain.arm(true,launch)&&!domain.preview().pending()&&domain.preview().port()==0,
          "local startup admitted without opening listener");
    unsigned reads=0;
    auto result=domain.advance([&]() noexcept {return ++reads==1;},present);
    check(reads==2&&result==SdkAsyncPreviewTurn::retired&&
          domain.preview().state()==AsyncPreviewState::stopped&&
          !domain.preview().pending()&&domain.preview().port()==0,
          "approval rechecked across real finite SDK wait before any command");
    const auto limit=now()+3000000;
    while(worker.state()!=SdkWebWorkerState::released&&worker.state()!=SdkWebWorkerState::quarantined){
        if(now()>=limit)std::abort();
        (void)domain.turn(false,present);vTaskDelay(1);
    }
    check(worker.state()==SdkWebWorkerState::released&&domain.preview().cleanup()==WebWorkerStop::released,
          "worker retires without any listener admission");
    check(!domain.arm(true,now()+3000000)&&domain.preview().completed()==0,"no rearm or request credit");
    std::puts("THERMION_SDK_ASYNC_WAKE_WITNESS bound=1 double_local_gate=1 no_listener=1 released=1");
    return n;
}

unsigned sdk_async_preview_retirement_checks(){
    using namespace web_worker_test;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_RETIREMENT_FAILURE %s\n",label);std::abort();}
        ++n;
    };
    static SelectedRuntimeRoot root;
    const auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    unsigned published=0;
    auto present=[&](char const* report) noexcept {
        ++published;return selected_runtime_publish(root,report);
    };
    auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},present);
    check(boot==SelectedBootStatus::ready&&published==1,"actual selected boot");
    auto& worker=SdkWebWorkerTask::instance();
    static SdkAsyncPreviewDomain domain(root,loop,now(),10000000,3000000,2000000);
    auto const& preview=domain.preview();
    bool local=true;
    unsigned local_reads=0;
    auto approval=[&]() noexcept {++local_reads;return local;};
    check(domain.arm(true,now()+3000000),"local domain armed");
    auto until=[&](auto condition){
        const auto limit=now()+3000000;
        while(!condition()){
            auto turn=domain.advance(approval,present);
            if(turn==SdkAsyncPreviewTurn::retired||turn==SdkAsyncPreviewTurn::owner_terminal||now()>=limit)std::abort();
        }
    };
    until([&]{return preview.port()!=0;});
    int peer=connect_peer(preview.port());
    until([&]{return preview.state()==AsyncPreviewState::reading&&preview.pending();});
    check(preview.pending()&&root.owner_available(),"pending real peer read");
    local=false;
    check(domain.advance(approval,present)==SdkAsyncPreviewTurn::retired&&
          preview.pending()&&preview.port()==0&&root.owner_available(),"web-only revoke leaves root live");
    const auto retired_reads=local_reads;
    check(signal_owner_display(owner)&&domain.advance(approval,present)==SdkAsyncPreviewTurn::retired&&
          published==2&&preview.pending()&&preview.completed()==0,
          "actual local display survives web retirement, priority preserves pending diagnostic");
    check(signal_owner_stop(owner)&&signal_owner_display(owner)&&
          domain.advance(approval,present)==SdkAsyncPreviewTurn::retired&&
          published==2&&root.inhibited()&&root.owner_available()&&preview.pending(),
          "STOP remains first after web retirement; coalesced display discarded");
    // The retired lane still provides finite cleanup wake while the
    // worker owns descriptors. No new preview command or authority.
    check(domain.advance(approval,present)==SdkAsyncPreviewTurn::retired&&
          preview.port()==0&&preview.completed()==0,"retired lane finite cleanup opportunity");
    const auto limit=now()+3000000;
    while(worker.state()!=SdkWebWorkerState::released){
        if(now()>=limit)std::abort();
        (void)domain.turn(false,present);vTaskDelay(1);
    }
    (void)domain.turn(false,present);
    check(preview.cleanup()==WebWorkerStop::released&&!preview.pending()&&eof(peer)&&
          preview.completed()==0,"exact stale result drained; peer release witnessed");
    (void)close(peer);
    // Once resource disposition is settled, a fresh trusted notification
    // still belongs to the root; a dead preview cannot re-arm.
    const auto delayed_display=[](void* opaque){
        vTaskDelay(1);
        if(!signal_owner_display(static_cast<TaskHandle_t>(opaque)))std::abort();
        vTaskDelete(nullptr);
    };
    if(xTaskCreate(delayed_display,"thm-q-display",4096,owner,tskIDLE_PRIORITY,nullptr)!=pdPASS)std::abort();
    check(domain.advance(approval,present)==SdkAsyncPreviewTurn::retired&&
          published==3&&local_reads==retired_reads&&!domain.arm(true,now()+3000000),
          "settled root waits for actual trusted display notification, no web gate or rearm");
    check(signal_owner_input_loss(owner)&&domain.advance(approval,present)==SdkAsyncPreviewTurn::owner_terminal&&
          !root.owner_available()&&root.inhibited()&&preview.completed()==0,
          "input loss terminal for root, separate from prior web retirement");
    check(domain.turn(true,present)==SdkAsyncPreviewTurn::owner_terminal&&published==3,
          "terminal owner never resumes or publishes");
    std::puts("THERMION_SDK_ASYNC_RETIREMENT_WITNESS priority=1 root_live=1 display=1 stop=1 cleanup=1 input_loss=1 terminal=1");
    return n;
}

}
