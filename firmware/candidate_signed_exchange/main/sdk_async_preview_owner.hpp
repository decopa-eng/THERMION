#pragma once
#include "sdk_network_owner_loop.hpp"
#include "sdk_web_worker_task.hpp"
#include "selected_runtime.hpp"
#include "web_async_preview.hpp"
#include "sdk_async_terminal_handoff.hpp"
#include <utility>
#ifdef ESP_PLATFORM
namespace thm::qualification {
// Isolated SDK qualification composition. Root and the two serialized
// lanes must outlive this bridge. No worker task handle, socket, indefinite
// preview wait, or selected entry registration. Owner dispatch wins every turn;
// live local-only approval, root inhibition and unavailable providers
// are rechecked before even consuming a worker result.
template<class Root> class SdkAsyncPreviewDomain;
template<class Root> class SdkAsyncPreviewOwner final {
    friend class SdkAsyncPreviewDomain<Root>;
    Root& root_;
    SdkNetworkOwnerLoop<Root>& loop_;
    SdkWebWorkerOwnerPort& worker_;
    AsyncWebPreview<SdkWebWorkerOwnerPort>& preview_;
    std::uint64_t launch_cutoff_{};
    bool bound_{},armed_{},ready_{},retired_{},owner_terminal_{},terminal_diagnostic_attempted_{};
    SdkAsyncCleanupHandoff terminal_handoff_{SdkAsyncCleanupHandoff::not_applicable};
    [[nodiscard]] static std::uint64_t finite_poll_upper(std::uint64_t now) noexcept {
        constexpr std::uint64_t quantum=10000;
        return now+std::min(quantum,UINT64_MAX-now);
    }
    [[nodiscard]] bool worker_live() const noexcept {
        const auto state=worker_.state();
        return state==SdkWebWorkerState::launching||state==SdkWebWorkerState::running;
    }
    [[nodiscard]] SdkAsyncWorkerDisposition worker_disposition(SdkWebWorkerState state) const noexcept {
        if(state==SdkWebWorkerState::launching||state==SdkWebWorkerState::running)
            return SdkAsyncWorkerDisposition::pending;
        if(state==SdkWebWorkerState::released&&worker_.stop_state()==WebWorkerStop::released)
            return SdkAsyncWorkerDisposition::released;
        return SdkAsyncWorkerDisposition::uncertain;
    }
    [[nodiscard]] SdkAsyncPreviewTurnResult handoff(SdkAsyncPreviewTurn turn) noexcept {
        using H=SdkAsyncCleanupHandoff;
        // A refused task/port never observes or latches owner state.
        if(turn!=SdkAsyncPreviewTurn::retired&&turn!=SdkAsyncPreviewTurn::owner_terminal)
            return {turn,H::not_applicable};
        if(terminal_handoff_!=H::not_applicable)return {turn,terminal_handoff_};
        const auto cleanup=sdk_async_cleanup_handoff(worker_disposition(worker_.state()),
            preview_.terminal_ticket(),preview_.pending(),terminal_diagnostic_attempted_);
        const SdkAsyncPreviewTurnResult result{turn,cleanup};
        if(!result.needs_cleanup_turn())terminal_handoff_=cleanup;
        return result;
    }
    void drain_diagnostic() noexcept {
        // No exact stale result may become current. A terminal worker
        // cannot publish any later result; one observation is enough to
        // avoid a retired lane spinning forever on an unresolved ticket.
        if(!preview_.pending())return;
        const bool live=worker_live();
        if(live||!terminal_diagnostic_attempted_){
            if(!live)terminal_diagnostic_attempted_=true;
            preview_.turn(platform_monotonic_tick(),WebAdmission::denied);
        }
    }
    [[nodiscard]] bool allowed(bool local) const noexcept {
        return local&&root_.thermal_denial_observed()&&
            root_.local_web_preview(true,WebMethod::head,false,{}).status()==200;
    }
    [[nodiscard]] SdkAsyncPreviewTurn retire() noexcept {
        retired_=true;preview_.stop();return SdkAsyncPreviewTurn::retired;
    }
    SdkAsyncPreviewOwner(Root& root,SdkNetworkOwnerLoop<Root>& loop,
        SdkWebWorkerOwnerPort& worker,AsyncWebPreview<SdkWebWorkerOwnerPort>& preview) noexcept:
        root_(root),loop_(loop),worker_(worker),preview_(preview){}
public:
    SdkAsyncPreviewOwner(SdkAsyncPreviewOwner const&)=delete;
    SdkAsyncPreviewOwner& operator=(SdkAsyncPreviewOwner const&)=delete;
    // Authorized serialized owner, retired lane only. No poll, consume,
    // producer, handle, raw ticket or payload; conservative observation
    // while the worker transitions, not an atomic multi-field snapshot.
    [[nodiscard]] std::optional<SdkAsyncPreviewTerminalDiagnostic> terminal_diagnostic() const noexcept {
        if(!loop_.owns_current(root_)||!bound_||!worker_.owns_current()||!retired_)return {};
        const auto state=worker_.state();
        const auto disposition=worker_disposition(state);
        const auto stack=(state==SdkWebWorkerState::released||state==SdkWebWorkerState::quarantined)?
            worker_.retirement_stack_free_bytes():std::nullopt;
        return SdkAsyncPreviewTerminalDiagnostic{preview_.terminal_ticket(),disposition,stack};
    }
    // Explicit owner-local presentation only, no implicit root event
    // dispatch, retry, stale result drain or selected runtime registration.
    template<class Present> [[nodiscard]] SdkAsyncTerminalPresentation present_terminal(Present&& present) const noexcept {
        const auto diagnostic=terminal_diagnostic();
        if(!diagnostic)return SdkAsyncTerminalPresentation::unavailable;
        const auto report=SdkAsyncTerminalReport::format(*diagnostic);
        if(!report||!present(*report))return SdkAsyncTerminalPresentation::failed;
        return SdkAsyncTerminalPresentation::published;
    }
    // One-shot local boot/qualification startup only: task creation is
    // not an owner-turn latency bound. No descriptor is opened here.
    // The later turn path observes readiness without submitting while
    // launching; advance uses only a bounded local notification wait.
    // The worker and preview must denote the same domain.
    [[nodiscard]] bool arm(bool local_approval,std::uint64_t cutoff) noexcept {
        if(!loop_.dispatch_available(root_)||bound_||retired_||!worker_.bind())return false;
        bound_=true;loop_.discard_local_read(root_);
        const auto admission=allowed(local_approval)?WebAdmission::admitted:WebAdmission::denied;
        if(!preview_.prepare_launch(platform_monotonic_tick(),cutoff,admission)||
           !worker_.start(true,cutoff)){
            (void)retire();return false;
        }
        launch_cutoff_=cutoff;armed_=true;return true;
    }
private:
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurn handle(
        NetworkOwnerEventResult const& event,bool local_approval,Present&& present) noexcept {
        if(owner_terminal_){
            if(terminal_handoff_==SdkAsyncCleanupHandoff::not_applicable)drain_diagnostic();
            return SdkAsyncPreviewTurn::owner_terminal;
        }
        auto result=selected_runtime_handle_event(root_,event,std::forward<Present>(present));
        if(result!=SelectedOwnerDisposition::keep_running){
            owner_terminal_=true;(void)retire();
            return SdkAsyncPreviewTurn::owner_terminal;
        }
        // Web retirement is not root retirement. STOP and all trusted local
        // owner notifications still dispatch before any stale diagnostic.
        const bool priority=event.stop||event.display||event.network.state!=NetworkLoopState::waiting;
        if(retired_){
            if(!priority&&terminal_handoff_==SdkAsyncCleanupHandoff::not_applicable)drain_diagnostic();
            return SdkAsyncPreviewTurn::retired;
        }
        if(event.stop||!armed_)return retire();
        const auto admission=allowed(local_approval)?WebAdmission::admitted:WebAdmission::denied;
        const auto now=platform_monotonic_tick();
        if(!ready_){
            if(!now||*now>=launch_cutoff_||!preview_.observe_boundary(now,admission))return retire();
            const auto state=worker_.state();
            if(state==SdkWebWorkerState::launching)
                return priority?SdkAsyncPreviewTurn::priority:SdkAsyncPreviewTurn::idle;
            if(state!=SdkWebWorkerState::running)return retire();
            ready_=true;
        }
        if(priority){
            // Checking expiry/revocation is not consuming a completion.
            if(!preview_.observe_boundary(now,admission))return retire();
            return SdkAsyncPreviewTurn::priority;
        }
        preview_.turn(now,admission);
        if(preview_.state()==AsyncPreviewState::stopped)return retire();
        return SdkAsyncPreviewTurn::idle;
    }
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurn turn_impl(bool local_approval,Present&& present) noexcept {
        if(!loop_.dispatch_available(root_)||!bound_||!worker_.owns_current())return SdkAsyncPreviewTurn::foreign;
        if(owner_terminal_)return handle({},false,std::forward<Present>(present));
        return handle(loop_.try_advance(),local_approval,std::forward<Present>(present));
    }
    // Trusted serialized local approval callable. Never sleep if a command
    // can be issued now; while launching or awaiting a result, allow a
    // finite owner notification wait. Observe approval before AND after the
    // wait; revocation cannot be mistaken for a valid worker completion.
    // After retirement only a live worker supplies a finite cleanup poll.
    // Return final handoff before restoring the ordinary root wait.
    // Not an SDK scheduler/latency bound, no new producer or external grant.
    // Keep the large owner event and SDK wait result in distinct bounded
    // compiler frames. The common wait helper does not change the cutoff,
    // notification dispatch, or non-consuming readiness predicate.
    [[nodiscard,gnu::noinline]] NetworkOwnerEventResult wait_cleanup_or_completion(
        std::uint64_t upper) noexcept {
        return loop_.advance_until(upper,[&]() noexcept {
            return preview_.completion_ready()||preview_.completion_rejected();
        });
    }
    template<class Present> [[nodiscard,gnu::noinline]] SdkAsyncPreviewTurn advance_terminal(
        Present&& present) noexcept {
        if(terminal_handoff_==SdkAsyncCleanupHandoff::not_applicable&&worker_live()&&
           !preview_.completion_ready()&&!preview_.completion_rejected())
            vTaskDelay(1);
        return handle({},false,std::forward<Present>(present));
    }
    template<class Present> [[nodiscard,gnu::noinline]] SdkAsyncPreviewTurn advance_retired(
        NetworkOwnerEventResult const& event,Present&& present) noexcept {
        if(event.stop||event.display||event.network.state!=NetworkLoopState::waiting)
            return handle(event,false,std::forward<Present>(present));
        if(terminal_handoff_!=SdkAsyncCleanupHandoff::not_applicable){
            // Final handoff was already returned: ordinary owner wake.
            const auto waited=loop_.advance();
            return handle(waited,false,std::forward<Present>(present));
        }
        if(worker_live()){
            // Let the root owner loop classify missing/reversed time.
            const auto now=platform_monotonic_tick();
            const auto waited=wait_cleanup_or_completion(now?finite_poll_upper(*now):0);
            return handle(waited,false,std::forward<Present>(present));
        }
        // Communicate a newly final worker transition before ordinary wait.
        return handle(event,false,std::forward<Present>(present));
    }
    template<class Local,class Present> [[nodiscard,gnu::noinline]] SdkAsyncPreviewTurn advance_active(
        NetworkOwnerEventResult const& event,Local&& local,Present&& present) noexcept {
        const bool before=local();
        if(!armed_||event.stop||event.display||event.network.state!=NetworkLoopState::waiting||
           (ready_&&!preview_.pending())||!allowed(before))
            return handle(event,before,std::forward<Present>(present));
        const auto now=platform_monotonic_tick();
        const auto cutoff=preview_.wake_cutoff();
        if(!now||!cutoff||!preview_.observe_boundary(now,WebAdmission::admitted))
            return retire();
        auto upper=std::min(*cutoff,finite_poll_upper(*now));
        if(!ready_)upper=std::min(upper,launch_cutoff_);
        if(upper<=*now)return handle(event,before,std::forward<Present>(present));
        // The readiness hint cannot consume the completion or supersede
        // owner events. Reobserve local approval after the finite wait.
        const auto waited=wait_cleanup_or_completion(upper);
        const bool after=local();
        return handle(waited,before&&after,std::forward<Present>(present));
    }
    template<class Local,class Present> [[nodiscard,gnu::noinline]] SdkAsyncPreviewTurn advance_impl(
        Local&& local,Present&& present) noexcept {
        if(!loop_.dispatch_available(root_)||!bound_||!worker_.owns_current())return SdkAsyncPreviewTurn::foreign;
        // Root retirement must not dispatch notifications or call local().
        if(owner_terminal_)return advance_terminal(std::forward<Present>(present));
        const auto event=loop_.try_advance();
        if(retired_)return advance_retired(event,std::forward<Present>(present));
        return advance_active(event,std::forward<Local>(local),std::forward<Present>(present));
    }
public:
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurnResult turn(bool local_approval,Present&& present) noexcept {
        const auto result=handoff(turn_impl(local_approval,std::forward<Present>(present)));
        if(result.turn!=SdkAsyncPreviewTurn::foreign)loop_.discard_local_read(root_);
        return result;
    }
    template<class Local,class Present> [[nodiscard]] SdkAsyncPreviewTurnResult advance(Local&& local,Present&& present) noexcept {
        const auto result=handoff(advance_impl(std::forward<Local>(local),std::forward<Present>(present)));
        if(result.turn!=SdkAsyncPreviewTurn::foreign)loop_.discard_local_read(root_);
        return result;
    }
    // The co-owned preview lane consumes its quiet turns too. A new bounded
    // local request is possible only after exact released cleanup, on the
    // original owner/root/loop, after a fresh nonblocking priority dispatch.
    // Never serve an earlier quiet observation, poll a worker, or wait here.
    template<class Present> [[nodiscard,gnu::noinline]] SelectedStatusDelivery status_request(
        Root const& root,SdkNetworkOwnerLoop<Root>& loop,bool local,std::string_view wire,std::uint64_t id,SelectedStatusSink sink,
        Present&& present) noexcept {
        if(&root!=&root_||&loop!=&loop_||!loop_.dispatch_available(root_)||
           !bound_||!worker_.owns_current())return SelectedStatusDelivery::refused;
        loop_.discard_local_read(root_);
        if(!retired_||owner_terminal_||terminal_handoff_!=SdkAsyncCleanupHandoff::released){
            loop_.reject_local_read(root_,id);
            return SelectedStatusDelivery::refused;
        }
        if(!loop_.request_local_read(root_,id))return SelectedStatusDelivery::refused;
        const auto event=loop_.try_advance();
        const auto result=handle(event,false,std::forward<Present>(present));
        if(result!=SdkAsyncPreviewTurn::retired||event.stop||event.display||
           event.network.state!=NetworkLoopState::waiting||event.network.wake){
            loop_.discard_local_read(root_);
            return SelectedStatusDelivery::refused;
        }
        // The only publishing path holds the same owner guard during
        // synchronous borrowed delivery. A failed sink retires the root.
        const auto delivery=root_.local_status_request(loop_,local,wire,id,sink);
        if(delivery==SelectedStatusDelivery::sink_failed)owner_terminal_=true;
        return delivery;
    }
};
// One serialized, boot-lifetime qualification domain. Construct the
// preview and the bridge together so neither can accidentally refer to
// another worker. The root and owner loop must outlive this domain.
template<class Root> class SdkAsyncPreviewDomain final {
    Root& root_;
    SdkWebWorkerOwnerPort worker_{};
    AsyncWebPreview<SdkWebWorkerOwnerPort> preview_;
    SdkAsyncPreviewOwner<Root> bridge_;
public:
    SdkAsyncPreviewDomain(Root& root,SdkNetworkOwnerLoop<Root>& loop,
        std::uint64_t start,std::uint64_t listener_life,std::uint64_t peer_life,
        std::uint64_t idle) noexcept:
        root_(root),preview_(worker_,start,listener_life,peer_life,idle),
        bridge_(root,loop,worker_,preview_){}
    SdkAsyncPreviewDomain(SdkAsyncPreviewDomain const&)=delete;
    SdkAsyncPreviewDomain& operator=(SdkAsyncPreviewDomain const&)=delete;
    [[nodiscard]] bool arm(bool local,std::uint64_t cutoff) noexcept {
        return bridge_.arm(local,cutoff);
    }
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurnResult turn(bool local,Present&& present) noexcept {
        return bridge_.turn(local,std::forward<Present>(present));
    }
    template<class Local,class Present> [[nodiscard]] SdkAsyncPreviewTurnResult advance(Local&& local,Present&& present) noexcept {
        return bridge_.advance(std::forward<Local>(local),std::forward<Present>(present));
    }
    template<class Present> [[nodiscard]] SelectedStatusDelivery status_request(
        Root const& root,SdkNetworkOwnerLoop<Root>& loop,bool local,std::string_view wire,std::uint64_t id,SelectedStatusSink sink,
        Present&& present) noexcept {
        return bridge_.status_request(root,loop,local,wire,id,sink,std::forward<Present>(present));
    }
    [[nodiscard]] std::optional<SdkAsyncPreviewTerminalDiagnostic> terminal_diagnostic() const noexcept {
        return bridge_.terminal_diagnostic();
    }
    template<class Present> [[nodiscard]] SdkAsyncTerminalPresentation present_terminal(Present&& present) const noexcept {
        return bridge_.present_terminal(std::forward<Present>(present));
    }
    [[nodiscard]] Root const& root() const noexcept {return root_;}
    [[nodiscard]] AsyncWebPreview<SdkWebWorkerOwnerPort> const& preview() const noexcept {return preview_;}
};
}
#endif
