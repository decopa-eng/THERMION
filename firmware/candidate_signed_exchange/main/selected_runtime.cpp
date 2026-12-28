#include "selected_runtime.hpp"
#include "sdk_network_owner_loop.hpp"
#include <cstdio>
#ifdef ESP_PLATFORM
// Separate, explicitly selected non-actuating image. No fixture main,
// GPIO, station initialization, NVS initialization, key or OTA mutation.
// No external producers are admitted yet. The only initial requests are
// boot-local logical STOP and presentation; subsequently the owner
// blocks rather than spins. This is not a Panda Breath release image.
extern "C" void app_main(){
    using namespace thm::qualification;
    // Boot-lifetime storage instead of putting the full root on the task stack.
    static SelectedRuntimeRoot root;
    const auto task=xTaskGetCurrentTaskHandle();
    SdkNetworkOwnerLoop loop(root,task,1000,5000);
    auto refuse=[&]() noexcept {root.close();std::puts("THERMION_SELECTED_RUNTIME REFUSED");};
    if(!signal_owner_stop(task)){refuse();return;}
    const auto stopped=loop.advance();
    if(!stopped.stop||!selected_runtime_event_ok(stopped)||!root.inhibited()){
        refuse();return;
    }
    if(!signal_owner_display(task)){refuse();return;}
    const auto first=loop.advance();
    if(!first.network.turn||!selected_runtime_event_ok(first)||!root.inhibited()){
        refuse();return;
    }
    const auto presentation=loop.advance();
    if(!presentation.display||!selected_runtime_event_ok(presentation)||!root.inhibited()){
        refuse();return;
    }
    std::puts("THERMION_SELECTED_RUNTIME INHIBITED_UNCONFIGURED");
    for(;;){
        const auto event=loop.advance();
        if(!selected_runtime_event_ok(event)||!root.inhibited()){refuse();return;}
    }
}
#endif
