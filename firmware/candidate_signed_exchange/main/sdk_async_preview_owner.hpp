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
    AsyncWebPreview<SdkWebWorkerTask>& preview_;
    bool retired_{};
public:
    SdkAsyncPreviewOwner(Root& root,SdkNetworkOwnerLoop<Root>& loop,
        AsyncWebPreview<SdkWebWorkerTask>& preview) noexcept:root_(root),loop_(loop),preview_(preview){}
    SdkAsyncPreviewOwner(SdkAsyncPreviewOwner const&)=delete;
    SdkAsyncPreviewOwner& operator=(SdkAsyncPreviewOwner const&)=delete;
    template<class Present> [[nodiscard]] SdkAsyncPreviewTurn turn(bool local_approval,Present&& present) noexcept {
        if(retired_){
            // Only drain an exact stale disposition, never restart.
            preview_.turn(platform_monotonic_tick(),WebAdmission::denied);
            return SdkAsyncPreviewTurn::retired;
        }
        auto event=loop_.try_advance();
        auto result=selected_runtime_handle_event(root_,event,std::forward<Present>(present));
        if(result!=SelectedOwnerDisposition::keep_running||event.stop){
            retired_=true;preview_.stop();return SdkAsyncPreviewTurn::retired;
        }
        const bool allowed=local_approval&&root_.thermal_denial_observed()&&
            root_.local_web_preview(true,WebMethod::head,false,{}).status()==200;
        const auto admission=allowed?WebAdmission::admitted:WebAdmission::denied;
        if(event.display||event.network.state!=NetworkLoopState::waiting){
            // Checking expiry/revocation is not consuming a completion.
            (void)preview_.observe_boundary(platform_monotonic_tick(),admission);
            return SdkAsyncPreviewTurn::priority;
        }
        preview_.turn(platform_monotonic_tick(),admission);
        return SdkAsyncPreviewTurn::idle;
    }
};
}
#endif
