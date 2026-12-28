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
    const auto boot=selected_runtime_boot(root,[&](std::uint32_t bits) noexcept {
        if(bits==owner_stop_bit)return signal_owner_stop(task);
        if(bits==owner_display_bit)return signal_owner_display(task);
        return false;
    },[&]() noexcept {return loop.try_advance();});
    if(boot!=SelectedBootStatus::ready){
        // The shared startup sequence has already retired the root.
        std::printf("THERMION_SELECTED_RUNTIME REFUSED boot=%u\n",static_cast<unsigned>(boot));
        return;
    }
    std::puts(selected_runtime_boot_report);
    for(;;){
        const auto event=loop.advance();
        if(!selected_runtime_event_ok(event)||!root.inhibited()){refuse();return;}
    }
}
#endif
