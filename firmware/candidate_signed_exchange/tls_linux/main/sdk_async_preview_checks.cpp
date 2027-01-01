#include "../../selected_status_fixture.hpp"
#include "sdk_async_preview_checks.hpp"
#include "sdk_async_preview_owner.hpp"
#include "sdk_async_preview_entry.hpp"
#include "sdk_web_worker_task.hpp"
#include "web_async_preview.hpp"
#include "selected_runtime.hpp"
#include "sdk_network_owner_loop.hpp"
#include "../../web_tcp_worker_checks.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <cstdlib>
#include <string>
namespace thm::qualification {
using Handoff=SdkAsyncCleanupHandoff;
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
        retired=result.turn==SdkAsyncPreviewTurn::retired;
        if(result.turn==SdkAsyncPreviewTurn::priority)++priority_turns;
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
        check(!SdkWebWorkerOwnerPort{}.bind()&&preview.completed()==0,"STOP cannot restart or credit request");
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
            if(got>0){result.append(bytes,static_cast<std::size_t>(got));if(result.size()>8192U+512U)std::abort();}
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
    check(!SdkWebWorkerOwnerPort{}.bind()&&preview.completed()==2,"domain not reusable after stop");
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
        check(turn.turn==SdkAsyncPreviewTurn::retired&&worker.state()==S::released&&
              preview.state()==AsyncPreviewState::stopped&&!preview.pending()&&preview.port()==0&&
              preview.cleanup()==WebWorkerStop::released,"startup revoked before first command, worker confirms release");
    }else{
        check(worker.state()==S::start_failed&&preview.state()==AsyncPreviewState::stopped&&
              preview.cleanup()==WebWorkerStop::uncertain,"denied startup never creates task or claims release");
    }
    const auto final_turn=domain.turn(false,present);
    check(final_turn.turn==SdkAsyncPreviewTurn::retired&&!final_turn.needs_cleanup_turn()&&
          final_turn.cleanup==(approved?Handoff::released:Handoff::uncertain),
          "startup terminal upper handoff distinguishes known release from refusal");
    const auto diag=domain.terminal_diagnostic();
    check(diag&&diag->ticket==AsyncPreviewTicketDisposition::none&&
          diag->worker==(approved?SdkAsyncWorkerDisposition::released:SdkAsyncWorkerDisposition::uncertain)&&
          !diag->minimum_untouched_stack_bytes,"owner terminal startup disposition and no Linux target measurement");
    check(!domain.arm(true,now()+3000000)&&!SdkWebWorkerOwnerPort{}.bind()&&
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
        a.result.store(!arm&&turn.turn==SdkAsyncPreviewTurn::foreign&&turn.cleanup==Handoff::not_applicable?1U:2U,std::memory_order_release);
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
    check(reads==2&&result.turn==SdkAsyncPreviewTurn::retired&&result.needs_cleanup_turn()&&
          domain.preview().state()==AsyncPreviewState::stopped&&
          !domain.preview().pending()&&domain.preview().port()==0,
          "approval rechecked across real finite SDK wait before any command");
    const auto limit=now()+3000000;
    while(worker.state()!=SdkWebWorkerState::released&&worker.state()!=SdkWebWorkerState::quarantined){
        if(now()>=limit)std::abort();
        vTaskDelay(1); // worker finishes while the upper task is doing no preview turns
    }
    check(worker.state()==SdkWebWorkerState::released&&domain.preview().cleanup()==WebWorkerStop::released,
          "worker retires without any listener admission");
    // The final no-ticket worker disposition must return before an
    // ordinary root wait, even when the worker settled between calls.
    struct HandoffObserver {TaskHandle_t task;std::atomic<bool> ran{};};
    static HandoffObserver observer{owner};
    auto observe=[](void* opaque){
        auto& value=*static_cast<HandoffObserver*>(opaque);
        value.ran.store(true,std::memory_order_release);
        if(!signal_owner_display(value.task))::thm::qualification::test_diagnostic::abort_at();
        vTaskDelete(nullptr);
    };
    if(xTaskCreate(observe,"thm-q-handoff-order",4096,&observer,tskIDLE_PRIORITY,nullptr)!=pdPASS)
        ::thm::qualification::test_diagnostic::abort_at();
    const auto finished=domain.advance([&]() noexcept {++reads;return false;},present);
    check(finished.turn==SdkAsyncPreviewTurn::retired&&finished.cleanup==Handoff::released&&
          !finished.needs_cleanup_turn()&&!observer.ran.load(std::memory_order_acquire)&&reads==2&&
          root.owner_available(),"final no-ticket handoff returned before ordinary root wait");
    check(!domain.arm(true,now()+3000000)&&domain.preview().completed()==0,"no rearm or request credit");
    std::puts("THERMION_SDK_ASYNC_HANDOFF_WAKE_WITNESS between_calls=1 no_ticket=1 no_wait=1 root_live=1");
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
            if(turn.turn==SdkAsyncPreviewTurn::retired||turn.turn==SdkAsyncPreviewTurn::owner_terminal||now()>=limit)std::abort();
        }
    };
    until([&]{return preview.port()!=0;});
    int peer=connect_peer(preview.port());
    until([&]{return preview.state()==AsyncPreviewState::reading&&preview.pending();});
    check(preview.pending()&&root.owner_available(),"pending real peer read");
    local=false;
    check(domain.advance(approval,present).turn==SdkAsyncPreviewTurn::retired&&
          preview.pending()&&preview.port()==0&&root.owner_available(),"web-only revoke leaves root live");
    const auto retired_reads=local_reads;
    check(signal_owner_display(owner)&&domain.advance(approval,present).turn==SdkAsyncPreviewTurn::retired&&
          published==2&&preview.pending()&&preview.completed()==0,
          "actual local display survives web retirement, priority preserves pending diagnostic");
    check(signal_owner_stop(owner)&&signal_owner_display(owner)&&
          domain.advance(approval,present).turn==SdkAsyncPreviewTurn::retired&&
          published==2&&root.inhibited()&&root.owner_available()&&preview.pending(),
          "STOP remains first after web retirement; coalesced display discarded");
    // The retired lane still provides finite cleanup wake while the
    // worker owns descriptors. No new preview command or authority.
    check(domain.advance(approval,present).turn==SdkAsyncPreviewTurn::retired&&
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
    check(domain.advance(approval,present).turn==SdkAsyncPreviewTurn::retired&&
          published==3&&local_reads==retired_reads&&!domain.arm(true,now()+3000000),
          "settled root waits for actual trusted display notification, no web gate or rearm");
    check(signal_owner_input_loss(owner)&&domain.advance(approval,present).turn==SdkAsyncPreviewTurn::owner_terminal&&
          !root.owner_available()&&root.inhibited()&&preview.completed()==0,
          "input loss terminal for root, separate from prior web retirement");
    check(domain.turn(true,present).turn==SdkAsyncPreviewTurn::owner_terminal&&published==3,
          "terminal owner never resumes or publishes");
    std::puts("THERMION_SDK_ASYNC_RETIREMENT_WITNESS priority=1 root_live=1 display=1 stop=1 cleanup=1 input_loss=1 terminal=1");
    return n;
}

unsigned sdk_async_preview_ready_checks(){
    using namespace web_worker_test;
    using S=AsyncPreviewState;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_READY_FAILURE %s\n",label);::thm::qualification::test_diagnostic::abort_at();}
        ++n;
    };
    static SelectedRuntimeRoot root;
    const auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    unsigned published=0;
    auto present=[&](char const* report) noexcept {
        ++published;return selected_runtime_publish(root,report);
    };
    const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},present);
    check(boot==SelectedBootStatus::ready&&published==1&&
          uxTaskPriorityGet(nullptr)>tskIDLE_PRIORITY,"actual prioritized owner boot");
    auto& worker=SdkWebWorkerTask::instance();
    {
        SdkAsyncPreviewDomain invalid(root,loop,now(),0,3000000,2000000);
        check(worker.state()==SdkWebWorkerState::dormant&&
              invalid.turn(true,present).turn==SdkAsyncPreviewTurn::foreign,
              "unbound invalid composition neither consumes startup nor dispatches root");
    }
    check(worker.state()==SdkWebWorkerState::dormant,"unbound destruction leaves dormant singleton untouched");
    static SdkAsyncPreviewDomain domain(root,loop,now(),10000000,3000000,2000000);
    auto const& preview=domain.preview();
    check(!domain.terminal_diagnostic(),"unbound owner cannot inspect terminal snapshot");
    using Presentation=SdkAsyncTerminalPresentation;
    unsigned terminal_publishes=0;
    auto count_terminal=[&](SdkAsyncTerminalReport const&) noexcept {++terminal_publishes;return true;};
    check(domain.present_terminal(count_terminal)==Presentation::unavailable&&terminal_publishes==0,
          "unbound presentation does not invoke sink");
    auto approval=[]() noexcept {return true;};
    check(domain.arm(true,now()+3000000)&&!preview.pending()&&!preview.completion_ready(),
          "arm does not open or publish work");
    check(!domain.terminal_diagnostic(),"live owner cannot inspect terminal snapshot");
    check(domain.present_terminal(count_terminal)==Presentation::unavailable&&terminal_publishes==0,
          "live presentation does not invoke sink");
    const auto until=[&](auto condition,auto drive){
        const auto limit=now()+3000000;
        while(!condition()){
            if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
            drive();vTaskDelay(1);
        }
    };
    auto drive=[&]{const auto turn=domain.turn(true,present);
        if(turn.turn==SdkAsyncPreviewTurn::retired||turn.turn==SdkAsyncPreviewTurn::owner_terminal)
            ::thm::qualification::test_diagnostic::abort_at();};
    until([&]{return preview.pending();},drive);
    check(preview.state()==S::opening&&preview.port()==0,"owner submitted open without consuming");
    until([&]{return preview.completion_ready();},[]{});
    check(preview.completion_ready()&&preview.pending()&&preview.port()==0,
          "actual worker published exact open but no owner grant");
    {
        SdkAsyncPreviewDomain duplicate(root,loop,now(),10000000,3000000,2000000);
        check(signal_owner_display(owner)&&!duplicate.arm(true,now()+3000000)&&
              duplicate.turn(true,present).turn==SdkAsyncPreviewTurn::foreign&&
              duplicate.advance(approval,present).turn==SdkAsyncPreviewTurn::foreign&&
              published==1&&preview.completion_ready()&&worker.state()==SdkWebWorkerState::running,
              "second composition cannot acquire worker or consume root notification");
        check(!duplicate.terminal_diagnostic(),"unbound duplicate cannot inspect diagnostic");
    }
    check(worker.stop_state()==WebWorkerStop::running&&preview.completion_ready()&&
          published==1,"duplicate destruction cannot stop live owner or clear exact publication");
    check(domain.advance(approval,present).turn==SdkAsyncPreviewTurn::priority&&
          published==2&&preview.pending()&&preview.completion_ready()&&preview.port()==0,
          "actual queued trusted display wins over ready completion");

    // The observer task runs strictly below this owner. With the result
    // already published, a blocking wait would admit the lower-priority
    // task; it would post a display before the owner consumes the result.
    // This is a scheduler-order witness, not a microsecond latency claim.
    struct IdleObserver {
        TaskHandle_t owner_task;
        std::atomic<bool> ran{false},posted{false};
    };
    static IdleObserver observer{owner};
    auto observe=[](void* opaque){
        auto& value=*static_cast<IdleObserver*>(opaque);
        value.ran.store(true,std::memory_order_release);
        if(!signal_owner_display(value.owner_task))::thm::qualification::test_diagnostic::abort_at();
        value.posted.store(true,std::memory_order_release);
        vTaskDelete(nullptr);
    };
    check(xTaskCreate(observe,"thm-q-ready-order",4096,&observer,tskIDLE_PRIORITY,nullptr)==pdPASS,
          "lower priority scheduling witness created");
    const auto turn=domain.advance(approval,present);
    check(turn.turn==SdkAsyncPreviewTurn::idle&&!observer.ran.load(std::memory_order_acquire)&&
          preview.state()==S::accepting&&preview.port()!=0&&!preview.pending()&&!preview.completion_ready()&&
          published==2,"ready result consumes without blocking or invented work");
    until([&]{return observer.posted.load(std::memory_order_acquire);},[]{});
    check(domain.advance(approval,present).turn==SdkAsyncPreviewTurn::priority&&published==3&&
          !preview.pending(),"real later display remains available");

    int peer=connect_peer(preview.port());
    until([&]{return preview.pending();},drive);
    until([&]{return preview.completion_ready();},[]{});
    check(preview.state()==S::accepting&&preview.pending()&&preview.completion_ready()&&
          preview.completed()==0,"real accept ready but not granted");
    unsigned reads=0;
    check(domain.advance([&]() noexcept {return ++reads==1;},present).turn==SdkAsyncPreviewTurn::retired&&
          reads==2&&preview.pending()&&preview.completion_ready()&&preview.port()==0&&
          preview.completed()==0,"second local gate revokes even when no wait is needed");
    const auto pending=domain.terminal_diagnostic();
    check(pending&&pending->ticket==AsyncPreviewTicketDisposition::pending&&
          !pending->minimum_untouched_stack_bytes&&preview.pending()&&preview.completion_ready(),
          "exact ready terminal observation does not drain or fake target stack");
    check(domain.present_terminal([&](SdkAsyncTerminalReport const& value) noexcept {
              ++terminal_publishes;return value.text().starts_with("THERMION_PREVIEW_TERMINAL ticket=pending worker=")&&
                  value.text().ends_with(" min_untouched_stack_bytes=unavailable");
          })==Presentation::published&&terminal_publishes==1&&preview.completion_ready(),
          "pending presentation preserves exact ticket");
    until([&]{return worker.state()==SdkWebWorkerState::released;},[]{});
    if(!signal_owner_stop(owner)||!signal_owner_display(owner))
        ::thm::qualification::test_diagnostic::abort_at();
    const auto stop_handoff=domain.advance(approval,present);
    check(stop_handoff.turn==SdkAsyncPreviewTurn::retired&&
          stop_handoff.cleanup==Handoff::final_ticket_pending&&stop_handoff.needs_cleanup_turn()&&
          root.inhibited()&&published==3&&preview.pending()&&preview.completion_ready(),
          "STOP precedes ready terminal diagnostic");
    // STOP invalidates the prior network wake. The required subsequent
    // root dispatch is itself priority even though the preview is retired.
    // It must not consume the diagnostic on that serviced network turn.
    const auto refresh_handoff=domain.turn(true,present);
    check(refresh_handoff.turn==SdkAsyncPreviewTurn::retired&&refresh_handoff.cleanup==Handoff::final_ticket_pending&&
          preview.pending()&&preview.completion_ready()&&published==3&&preview.completed()==0,
          "post-STOP scheduled root refresh precedes ready diagnostic");
    const auto drained_handoff=domain.advance(approval,present);
    check(drained_handoff.turn==SdkAsyncPreviewTurn::retired&&drained_handoff.cleanup==Handoff::released&&
          !drained_handoff.needs_cleanup_turn()&&!preview.pending()&&!preview.completion_ready()&&preview.completed()==0&&preview.port()==0,
          "retired exact result drains without granting peer or response");
    check(preview.cleanup()==WebWorkerStop::released&&eof(peer),"actual peer and listener release confirmed");
    const auto final=domain.terminal_diagnostic();
    check(final&&final->ticket==AsyncPreviewTicketDisposition::drained&&
          final->worker==SdkAsyncWorkerDisposition::released&&!final->minimum_untouched_stack_bytes&&
          domain.terminal_diagnostic()==final&&preview.completed()==0,"passive repeated terminal snapshot");
    check(domain.present_terminal([&](SdkAsyncTerminalReport const&) noexcept {
              ++terminal_publishes;return false;
          })==Presentation::failed&&terminal_publishes==2&&domain.terminal_diagnostic()==final,
          "failed sink has no drain, root mutation or retry");
    check(domain.present_terminal(sdk_async_terminal_stdout)==Presentation::published&&
          domain.terminal_diagnostic()==final,"actual typed local stdout publication");
    // Actual Linux stream failure, not simulated delivery; fixture alone
    // restores the captured stream and clears its error indicator.
    const int fd=::fileno(stdout);
    const int saved=::dup(fd);
    const int full=::open("/dev/full",O_WRONLY);
    if(fd<0||saved<0||full<0||::dup2(full,fd)!=fd||::close(full)!=0)
        ::thm::qualification::test_diagnostic::abort_at();
    const auto failed=domain.present_terminal(sdk_async_terminal_stdout);
    const bool stream_failed=std::ferror(stdout)!=0;
    if(::dup2(saved,fd)!=fd||::close(saved)!=0)::thm::qualification::test_diagnostic::abort_at();
    const auto sticky=domain.present_terminal(sdk_async_terminal_stdout);
    std::clearerr(stdout);
    check(failed==Presentation::failed&&stream_failed&&sticky==Presentation::failed&&
          domain.terminal_diagnostic()==final,"actual failed and sticky stream cannot claim publication");
    struct ForeignProbe {decltype(domain)* target;std::atomic<bool> observed{};std::atomic<bool> denied{};std::atomic<bool> report_denied{};};
    ForeignProbe foreign{&domain};
    auto inspect=[](void* opaque) {
        auto& f=*static_cast<ForeignProbe*>(opaque);
        const auto denied_turn=f.target->advance([]() noexcept {std::abort();return false;},
            [](char const*) noexcept {std::abort();return false;});
        f.denied.store(!f.target->terminal_diagnostic()&&denied_turn.turn==SdkAsyncPreviewTurn::foreign&&
            denied_turn.cleanup==Handoff::not_applicable&&!denied_turn.needs_cleanup_turn(),std::memory_order_relaxed);
        bool called=false;
        const auto presentation=f.target->present_terminal([&](SdkAsyncTerminalReport const&) noexcept {
            called=true;return true;
        });
        f.report_denied.store(!called&&presentation==Presentation::unavailable,std::memory_order_relaxed);
        f.observed.store(true,std::memory_order_release);vTaskDelete(nullptr);
    };
    check(xTaskCreate(inspect,"thm-q-diag-foreign",4096,&foreign,tskIDLE_PRIORITY,nullptr)==pdPASS,
          "foreign diagnostic witness task created");
    until([&]{return foreign.observed.load(std::memory_order_acquire);},[]{});
    check(foreign.denied.load(std::memory_order_relaxed)&&domain.terminal_diagnostic()==final,
          "foreign task refused, owner snapshot unchanged");
    check(foreign.report_denied.load(std::memory_order_relaxed)&&terminal_publishes==2,
          "foreign terminal report sink never invoked");
    (void)close(peer);
    check(!domain.arm(true,now()+3000000)&&!SdkWebWorkerOwnerPort{}.bind()&&
          preview.completed()==0&&!preview.completion_ready(),"one shot, no stale response credit");
    std::puts("THERMION_SDK_ASYNC_READY_WITNESS exact=1 non_consuming=1 priority=1 no_block_order=1 double_gate=1 stale=1 released=1");
    std::puts("THERMION_SDK_ASYNC_DIAGNOSTIC_WITNESS owner=1 foreign_refused=1 pending=1 drained=1 released=1 linux_stack_unavailable=1");
    std::puts("THERMION_SDK_ASYNC_HANDOFF_READY_WITNESS terminal_ticket_pending=1 priority=1 drained=1 foreign_refused=1");
    return n;
}

// Actual single-core SDK scheduler: owner is higher priority than the
// worker. No fixture delay, yield or root dispatch after terminal input loss.
unsigned sdk_async_preview_terminal_progress_checks(){
    using namespace web_worker_test;
    using T=SdkAsyncPreviewTurn;
    using S=SdkWebWorkerState;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_TERMINAL_PROGRESS_FAILURE %s\n",label);::thm::qualification::test_diagnostic::abort_at();}
        ++n;
    };
    static SelectedRuntimeRoot root;
    auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    unsigned published=0,reads=0;
    auto present=[&](char const* report) noexcept {++published;return selected_runtime_publish(root,report);};
    auto approval=[&]() noexcept {++reads;return true;};
    const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},present);
    check(boot==SelectedBootStatus::ready&&published==1,"root boot");
    static SdkAsyncPreviewDomain domain(root,loop,now(),10000000,3000000,2000000);
    auto& worker=SdkWebWorkerTask::instance();
    auto const& preview=domain.preview();
    check(domain.arm(true,now()+3000000),"worker armed");
    const auto drive_until=[&](auto condition){
        const auto limit=now()+3000000;
        while(!condition()){
            if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
            const auto t=domain.advance(approval,present);
            if(t.turn==T::owner_terminal||t.turn==T::retired||t.turn==T::foreign)::thm::qualification::test_diagnostic::abort_at();
        }
    };
    drive_until([&]{return preview.port()!=0;});
    int peer=connect_peer(preview.port());
    drive_until([&]{return preview.state()==AsyncPreviewState::reading&&preview.pending();});
    check(worker.state()==S::running&&preview.pending()&&root.owner_available(),"real worker owns peer, exact pending read");
    if(!signal_owner_input_loss(owner))::thm::qualification::test_diagnostic::abort_at();
    auto outcome=domain.advance(approval,present);
    check(outcome.turn==T::owner_terminal&&outcome.cleanup==Handoff::worker_pending&&outcome.needs_cleanup_turn()&&
          !root.owner_available()&&root.inhibited()&&preview.port()==0&&preview.completed()==0,
          "owner input loss while worker still live");
    check(worker.state()==S::running,"lower priority worker not yet scheduled");
    const auto terminal_reads=reads;
    const auto limit=now()+3000000;
    unsigned turns=0;
    while(outcome.needs_cleanup_turn()){
        if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
        outcome=domain.advance(approval,present);
        if(outcome.turn!=T::owner_terminal)::thm::qualification::test_diagnostic::abort_at();
        ++turns;
    }
    check(turns>0&&outcome.cleanup==Handoff::released&&worker.state()==S::released&&reads==terminal_reads&&published==1,
          "upper task continues only required turns, no approval or root callback");
    check(domain.advance(approval,present)==outcome&&
          preview.cleanup()==WebWorkerStop::released&&!preview.pending()&&preview.completed()==0&&eof(peer),
          "exact stopped diagnostic drained, real peer EOF");
    (void)close(peer);
    // No settled wait, nor notification consumption/dispatch after root loss.
    struct IdleWitness {std::atomic<bool> ran{};};
    static IdleWitness witness;
    auto idle=[](void* opaque){static_cast<IdleWitness*>(opaque)->ran.store(true,std::memory_order_release);vTaskDelete(nullptr);};
    check(xTaskCreate(idle,"thm-q-terminal-order",4096,&witness,tskIDLE_PRIORITY,nullptr)==pdPASS&&
          signal_owner_display(owner)&&domain.advance(approval,present)==outcome&&
          !witness.ran.load(std::memory_order_acquire)&&reads==terminal_reads&&published==1,
          "settled terminal advance neither waits nor dispatches");
    std::uint32_t received{};
    check(xTaskNotifyWait(0,UINT32_MAX,&received,0)==pdTRUE&&(received&owner_display_bit)!=0&&
          domain.turn(true,present)==outcome&&!root.owner_available()&&root.inhibited(),
          "post-terminal notification not consumed and root cannot revive");
    std::puts("THERMION_SDK_ASYNC_TERMINAL_PROGRESS_WITNESS worker_live=1 owner_yield=1 exact_drain=1 peer_eof=1 no_dispatch=1 settled_nonblocking=1");
    std::puts("THERMION_SDK_ASYNC_HANDOFF_UPPER_WITNESS result_driven=1 settled_release=1 stable=1 no_dispatch=1");
    return n;
}

// Execute the exact retained C3 entry functions, not a test-only
// domain or port. The fixture uses only read-only worker observations;
// no raw listen port, ticket, worker handle or authorization is exported.
unsigned sdk_async_preview_entry_checks(bool approved){
    using namespace web_worker_test;
    using T=SdkAsyncPreviewTurn;
    using W=SdkWebWorkerState;
    using P=SdkAsyncTerminalPresentation;
    unsigned n=0;
    auto check=[&](bool ok,char const* label){
        if(!ok){std::fprintf(stderr,"THERMION_SDK_ASYNC_ENTRY_FAILURE %s\n",label);::thm::qualification::test_diagnostic::abort_at();}
        ++n;
    };
    static SelectedRuntimeRoot root,wrong_root;
    const auto owner=xTaskGetCurrentTaskHandle();
    static SdkNetworkOwnerLoop loop(root,owner,20000,100000);
    static unsigned reads=0;
    const auto approval=[]() noexcept {++reads;return true;};
    const auto never=[]() noexcept -> bool {std::abort();};
    const auto refused=SdkAsyncPreviewTurnResult{};
    constexpr std::string_view get_wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    constexpr std::string_view head_wire="HEAD /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    const auto refused_status=[](SelectedStatusObservation const& r) noexcept {
        return r.delivery==SelectedStatusDelivery::refused&&r.calls==0&&
            r.status()==403&&!r.content_length()&&r.body().empty();
    };
    const SdkAsyncPreviewTerminalDiagnostic sentinel{AsyncPreviewTicketDisposition::rejected,
        SdkAsyncWorkerDisposition::uncertain,42};
    SdkAsyncPreviewTerminalDiagnostic diagnostic=sentinel;
    auto& worker=SdkWebWorkerTask::instance();
    check(thm_async_target_domain_turn(never)==refused&&thm_async_target_domain_turn(nullptr)==refused&&
          !thm_async_target_domain_diagnostic(diagnostic)&&diagnostic==sentinel&&
          thm_async_target_domain_present()==P::unavailable&&worker.state()==W::dormant,
          "unarmed entry inert, no callback or output mutation");
    check(!thm_async_target_domain_arm(wrong_root,loop,true,now(),now()+3000000)&&
          worker.state()==W::dormant,"wrong root cannot reserve entry");
    struct Foreign {
        SelectedRuntimeRoot& root;
        SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop;
        std::atomic<bool> done{},denied{};
    };
    static Foreign foreign{root,loop};
    const auto run_foreign=[&]{
        foreign.done.store(false,std::memory_order_relaxed);
        foreign.denied.store(false,std::memory_order_relaxed);
        const auto probe=[](void* opaque){
            auto& f=*static_cast<Foreign*>(opaque);
            const SdkAsyncPreviewTerminalDiagnostic before{AsyncPreviewTicketDisposition::rejected,
                SdkAsyncWorkerDisposition::uncertain,42};
            auto out=before;
            const bool denied=!thm_async_target_domain_arm(f.root,f.loop,true,now(),now()+3000000)&&
                thm_async_target_domain_turn([]() noexcept -> bool {std::abort();})==SdkAsyncPreviewTurnResult{}&&
                !thm_async_target_domain_diagnostic(out)&&out==before&&
                thm_async_target_domain_present()==SdkAsyncTerminalPresentation::unavailable&&
                capture_status_probe(f.root,f.loop,true,"GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n").status()==403;
            f.denied.store(denied,std::memory_order_relaxed);
            f.done.store(true,std::memory_order_release);
            vTaskDelete(nullptr);
        };
        if(xTaskCreate(probe,"thm-q-entry-foreign",4096,&foreign,tskIDLE_PRIORITY,nullptr)!=pdPASS)
            ::thm::qualification::test_diagnostic::abort_at();
        const auto limit=now()+3000000;
        while(!foreign.done.load(std::memory_order_acquire)){
            if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
            vTaskDelay(1);
        }
        return foreign.denied.load(std::memory_order_relaxed);
    };
    check(run_foreign()&&worker.state()==W::dormant,"foreign before arm cannot claim slot or inspect");
    const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        return xTaskNotify(owner,bits,eSetBits)==pdPASS;
    },[&]() noexcept {return loop.try_advance();},[&](char const* report) noexcept {
        return selected_runtime_publish(root,report);
    });
    check(boot==SelectedBootStatus::ready&&root.inhibited()&&root.thermal_denial_observed(),
          "explicit inhibited local root boot");
    const auto start=now();
    check(thm_async_target_domain_arm(root,loop,approved,start,start+3000000)==approved,
          "only explicit owner arm, false local approval refuses");
    check(!thm_async_target_domain_arm(root,loop,true,now(),now()+3000000)&&reads==0,
          "same task duplicate does not rebind or call gate");
    if(!approved){
        check(worker.state()==W::start_failed,"denied startup never starts worker");
        const auto denied=thm_async_target_domain_turn(never);
        check(denied.turn==T::retired&&denied.cleanup==Handoff::uncertain&&!denied.needs_cleanup_turn(),
              "denied arm is terminal uncertain, not released");
        check(thm_async_target_domain_diagnostic(diagnostic)&&diagnostic.ticket==AsyncPreviewTicketDisposition::none&&
              diagnostic.worker==SdkAsyncWorkerDisposition::uncertain&&!diagnostic.minimum_untouched_stack_bytes&&
              thm_async_target_domain_present()==P::published,"denied startup owner-local truthful report");
        check(run_foreign()&&!thm_async_target_domain_arm(root,loop,true,now(),now()+3000000),
              "foreign and duplicate denied after refused startup");
        check(refused_status(capture_status_probe(root,loop,true,get_wire)),
              "uncertain startup cleanup cannot admit local status");
        std::puts("THERMION_SDK_ASYNC_ENTRY_DENIED_WITNESS one_shot=1 uncertain=1 no_task=1 foreign_refused=1");
        return n;
    }
    check(worker.state()==W::launching&&!thm_async_target_domain_diagnostic(diagnostic)&&diagnostic==sentinel&&
          thm_async_target_domain_present()==P::unavailable,"arm launches worker but no terminal access");
    check(run_foreign(),"foreign after arm refused without invoking approval");
    const auto ready_limit=now()+3000000;
    while(worker.state()==W::launching){
        if(now()>=ready_limit)::thm::qualification::test_diagnostic::abort_at();
        vTaskDelay(1);
    }
    check(worker.state()==W::running,"actual SDK worker ready");
    // First idle owner turn submits the open ticket. The lower priority
    // worker cannot consume it until the owner allows scheduling.
    SdkAsyncPreviewTurnResult result;
    do{
        if(now()>=ready_limit)::thm::qualification::test_diagnostic::abort_at();
        result=thm_async_target_domain_turn(approval);
        if(result.turn!=T::priority&&result.turn!=T::idle)::thm::qualification::test_diagnostic::abort_at();
    }while(result.turn!=T::idle);
    check(reads>0&&result.cleanup==Handoff::not_applicable,"live gate and first bounded preview command");
    check(refused_status(capture_status_api(root,loop,true,WebMethod::get))&&
          refused_status(capture_status_probe(root,loop,true,get_wire)),
          "active preview consumes the otherwise quiet read opportunity");
    check(signal_owner_stop(owner)&&signal_owner_display(owner)&&
          thm_async_target_domain_turn(nullptr)==refused,"null callback cannot consume queued STOP");
    result=thm_async_target_domain_turn(approval);
    check(result.turn==T::retired&&result.cleanup==Handoff::worker_pending&&result.needs_cleanup_turn()&&
          root.inhibited()&&root.owner_available(),"STOP priority propagates live worker disposition");
    check(thm_async_target_domain_diagnostic(diagnostic)&&diagnostic.ticket==AsyncPreviewTicketDisposition::pending&&
          diagnostic.worker==SdkAsyncWorkerDisposition::pending,"STOP preserves exact outstanding ticket");
    check(refused_status(capture_status_probe(root,loop,true,get_wire)),
          "cleanup pending refuses local status without draining worker");
    const auto stopped_reads=reads;
    const auto limit=now()+3000000;
    while(result.needs_cleanup_turn()){
        if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
        result=thm_async_target_domain_turn(never);
        if(result.turn!=T::retired)::thm::qualification::test_diagnostic::abort_at();
    }
    check(result.cleanup==Handoff::released&&worker.state()==W::released&&reads==stopped_reads,
          "typed entry result alone drives cleanup to actual release");
    check(thm_async_target_domain_diagnostic(diagnostic)&&diagnostic.ticket==AsyncPreviewTicketDisposition::drained&&
          diagnostic.worker==SdkAsyncWorkerDisposition::released&&!diagnostic.minimum_untouched_stack_bytes&&
          thm_async_target_domain_present()==P::published,"released exact drain and real terminal stdout");
    check(run_foreign()&&!thm_async_target_domain_arm(root,loop,true,now(),now()+3000000),
          "foreign and duplicate denied after release");
    SdkNetworkOwnerLoop wrong_loop(root,owner,20000,100000);
    check(refused_status(capture_status_probe(wrong_root,loop,true,get_wire))&&
          refused_status(capture_status_probe(root,wrong_loop,true,get_wire)),
          "released domain still requires exact root and loop binding");
    std::uint64_t status_id{};
    {
        std::size_t length{};
        bool get_ok{};
        {
            struct Context {
                SelectedRuntimeRoot& root;
                SdkNetworkOwnerLoop<SelectedRuntimeRoot>& loop;
                std::uint64_t id;
                std::string_view wire;
                std::size_t length{};
                unsigned calls{};
            } context{root,loop,++status_id,get_wire};
            const SelectedStatusSink sink{&context,[](void* opaque,SelectedStatusResponse const& get) noexcept {
                auto& c=*static_cast<Context*>(opaque);++c.calls;
                c.length=get.content_length();
                // A reentrant domain turn cannot consume priority events,
                // call approval or run the retired lane handler.
                return get.status()==200&&get.projection()==SelectedStatus::stale&&
                    !get.body().empty()&&get.body().size()==c.length&&
                    thm_async_target_domain_turn([]() noexcept -> bool {std::abort();})==SdkAsyncPreviewTurnResult{}&&
                    thm_selected_status_request_probe(c.root,c.loop,true,c.wire,c.id,SelectedStatusSink{})==
                        SelectedStatusDelivery::refused;
            }};
            get_ok=thm_selected_status_request_probe(root,loop,true,get_wire,status_id,sink)==SelectedStatusDelivery::delivered&&
                context.calls==1;
            length=context.length;
        }
        const auto head=capture_status_probe(root,loop,true,head_wire,++status_id);
        check(get_ok&&head.status()==200&&head.projection()==SelectedStatus::stale&&
              head.content_length()==length&&head.body().empty(),
              "released preview exposes only fresh owner-local stale-witness projection");
    }
    check(refused_status(capture_status_probe(root,loop,false,get_wire,++status_id))&&
          capture_status_probe(root,loop,true,"GET /status",++status_id).status()==400&&
          capture_status_probe(root,loop,true,get_wire,++status_id).status()==200,
          "denied and malformed requests cannot replace a new bounded read");
    // A pre-existing quiet read must not survive a later queued priority
    // STOP. Even after release, the status probe must dispatch that STOP
    // first, refuse this request, and require a new quiet owner turn.
    check(loop.try_advance().network.state==NetworkLoopState::waiting&&signal_owner_stop(owner)&&
          refused_status(capture_status_probe(root,loop,true,get_wire,++status_id))&&
          root.inhibited()&&root.owner_available()&&
          refused_status(capture_status_api(root,loop,true,WebMethod::get))&&
          loop.try_advance().network.state==NetworkLoopState::serviced&&
          capture_status_probe(root,loop,true,get_wire,++status_id).projection()==SelectedStatus::stale,
          "new STOP supersedes previously quiet request opportunity");
    check(signal_owner_input_loss(owner)&&
          refused_status(capture_status_probe(root,loop,true,get_wire,++status_id))&&
          (result=thm_async_target_domain_turn(never)).turn==T::owner_terminal&&
          result.cleanup==Handoff::released&&!result.needs_cleanup_turn()&&!root.owner_available(),
          "terminal root remains distinct from web retirement");
    check(signal_owner_display(owner)&&refused_status(capture_status_probe(root,loop,true,get_wire,++status_id))&&
          thm_async_target_domain_turn(never)==result&&
          thm_async_target_domain_turn(nullptr)==refused&&reads==stopped_reads,
          "settled terminal entry nonblocking and no approval");
    std::uint32_t received{};
    check(xTaskNotifyWait(0,UINT32_MAX,&received,0)==pdTRUE&&(received&owner_display_bit)!=0&&
          root.inhibited(),"terminal notification remains unconsumed");
    std::puts("THERMION_SDK_ASYNC_ENTRY_WITNESS unarmed=1 foreign=1 wrong_root=1 duplicate=1 null=1 stop=1 exact_drain=1 released=1 terminal=1");
    std::puts("THERMION_SDK_ASYNC_STATUS_OWNER_WITNESS active_refused=1 cleanup_refused=1 exact_binding=1 released_stale=1 superseded=1 loss_refused=1");
    return n;
}
}
