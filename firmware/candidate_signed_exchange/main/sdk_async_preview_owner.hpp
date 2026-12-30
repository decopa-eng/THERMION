#pragma once
#include "sdk_network_owner_loop.hpp"
#include "sdk_web_worker_task.hpp"
#include "selected_runtime.hpp"
#include "web_async_preview.hpp"
#include <utility>
#ifdef ESP_PLATFORM
namespace thm::qualification {
enum class SdkAsyncPreviewTurn : std::uint8_t { idle, priority, retired };
// Isolated SDK qualification composition. Root and the two serialized
// lanes must outlive this bridge. No task handle, socket, owner wait,
// or selected entry registration. Owner dispatch wins every turn;
// live local-only approval, root inhibition and unavailable providers
// are rechecked before even consuming a worker result.
template<class Root> class SdkAsyncPreviewOwner final {
    Root& root_;
    SdkNetworkOwnerLoop<Root>& loop_;
    SdkWebWorkerTask& worker_;
    AsyncWebPreview<SdkWebWorkerTask>& preview_;
    std::uint64_t launch_cutoff_{};
    bool armed_{},ready_{},retired_{};
    [[nodiscard]] bool allowed(bool local) const noexcept {
        return local&&root_.thermal_denial_observed()&&
            root_.local_web_preview(true,WebMethod::head,false,{}).status()==200;
    }
    [[nodiscard]] SdkAsyncPreviewTurn retire() noexcept {
        retired_=true;preview_.stop();return SdkAsyncPreviewTurn::retired;
    }
public:
    SdkAsyncPreviewOwner(Root& root,SdkNetworkOwnerLoop<Root>& loop,
        SdkWebWorkerTask& worker,AsyncWebPreview<SdkWebWorkerTask>& preview) noexcept:
        root_(root),loop_(loop),worker_(worker),preview_(preview){}
    SdkAsyncPreviewOwner(SdkAsyncPreviewOwner const&)=delete;
    SdkAsyncPreviewOwner& operator=(SdkAsyncPreviewOwner const&)=delete;
    // One-shot local boot/qualification startup only: task creation is
    // not an owner-turn latency bound. No descriptor is opened here.
    // The later turn path observes readiness without waiting or submitting
    // while launching. The worker and preview must denote the same domain.
    [[nodiscard]] bool arm(bool local_approval,std::uint64_t cutoff) noexcept {
        if(armed_||retired_)return false;
        const auto admission=allowed(local_approval)?WebAdmission::admitted:WebAdmission::denied;
        if(!preview_.prepare_launch(platform_monotonic_tick(),cutoff,admission)||
           !worker_.start(true,cutoff)){
            (void)retire();return false;
        }
        launch_cutoff_=cutoff;armed_=true;return true;
    }
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurn turn(bool local_approval,Present&& present) noexcept {
        if(retired_){
            // Only drain an exact stale disposition, never restart.
            preview_.turn(platform_monotonic_tick(),WebAdmission::denied);
            return SdkAsyncPreviewTurn::retired;
        }
        auto event=loop_.try_advance();
        auto result=selected_runtime_handle_event(root_,event,std::forward<Present>(present));
        if(result!=SelectedOwnerDisposition::keep_running||event.stop||!armed_)return retire();
        const auto admission=allowed(local_approval)?WebAdmission::admitted:WebAdmission::denied;
        const auto now=platform_monotonic_tick();
        const bool priority=event.display||event.network.state!=NetworkLoopState::waiting;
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
};
// One serialized, boot-lifetime qualification domain. Construct the
// preview and the bridge together so neither can accidentally refer to
// another worker. The root and owner loop must outlive this domain.
template<class Root> class SdkAsyncPreviewDomain final {
    Root& root_;
    SdkWebWorkerTask& worker_=SdkWebWorkerTask::instance();
    AsyncWebPreview<SdkWebWorkerTask> preview_;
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
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurn turn(bool local,Present&& present) noexcept {
        return bridge_.turn(local,std::forward<Present>(present));
    }
    [[nodiscard]] Root const& root() const noexcept {return root_;}
    [[nodiscard]] AsyncWebPreview<SdkWebWorkerTask> const& preview() const noexcept {return preview_;}
};
}
#endif
