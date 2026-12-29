#include "selected_runtime.hpp"
#include "sdk_network_owner_loop.hpp"
#include "sdk_resource_sample.hpp"
#include <cstdio>
#ifdef ESP_PLATFORM
#include "esp_system.h"
namespace {
// One raw SDK reset-cause observation; not a verified prior fault, boot
// attestation, electrical diagnosis, or permission to resume operation.
[[gnu::noinline]] void report_boot_reset() noexcept {
    std::printf("THERMION_SELECTED_RESET scope=raw_sdk_observation reason=%u\n",
                static_cast<unsigned>(esp_reset_reason()));
}
// ESP-IDF RISC-V returns the minimum untouched stack in bytes, not
// upstream FreeRTOS words. One scan after boot diagnostics, before idle;
// not a hard peak bound, and subsequent logging/turns are not measured.
[[gnu::noinline]] void report_boot_stack() noexcept {
    static_assert(sizeof(StackType_t)==1);
    const auto free_min=uxTaskGetStackHighWaterMark(nullptr);
    if(free_min>CONFIG_ESP_MAIN_TASK_STACK_SIZE){
        std::puts("THERMION_SELECTED_STACK unavailable");
        return;
    }
    std::printf("THERMION_SELECTED_STACK scope=main_task phase=inhibited_boot "
                "minimum_free_bytes=%u configured_bytes=%u\n",
                static_cast<unsigned>(free_min),
                static_cast<unsigned>(CONFIG_ESP_MAIN_TASK_STACK_SIZE));
}
// One diagnostic sample after logical STOP and before the idle wait.
// No active control deadline, network, periodic measurement, heap-minimum
// reset or new task. The SDK traversal budget is checked after return;
// it is NOT a real-time execution bound. No output value on failure.
[[gnu::noinline]] void report_boot_heap() noexcept {
    const auto sample=thm::sample_internal_heap(10000);
    if(sample.status!=thm::ResourceSampleStatus::sampled){
        std::printf("THERMION_SELECTED_HEAP unavailable status=%u\n",
                    static_cast<unsigned>(sample.status));
        return;
    }
    std::printf("THERMION_SELECTED_HEAP scope=global_internal_8bit phase=inhibited_boot "
                "free_bytes=%zu allocated_bytes=%zu largest_free_block=%zu "
                "sum_per_heap_minimum_free_bytes=%zu elapsed_us=%llu\n",
                sample.free_bytes,sample.allocated_bytes,sample.largest_free_block,
                sample.minimum_free_bytes,
                static_cast<unsigned long long>(sample.ended_us-sample.began_us));
}
// Keep the original checked presentation sink common to boot and the
// long-lived owner loop. It contains no network transport or device data.
using namespace thm::qualification;
using SelectedOwnerLoop=SdkNetworkOwnerLoop<SelectedRuntimeRoot>;
[[nodiscard]] bool present_selected(SelectedRuntimeRoot const& root,char const* report) noexcept {
    const auto bytes=selected_web_preview_size(root);
    if(!bytes)return false;
    return std::puts(report)>=0&&
        std::printf("THERMION_SELECTED_WEB preview=static_only transport=unavailable gzip_bytes=%zu\n",*bytes)>=0;
}
// Keep the one-time startup event temporaries out of the persistent
// app_main frame. The same serialized root, task and loop survive boot;
// no extra task, notification slot, cached event or restart is introduced.
[[nodiscard,gnu::noinline]] SelectedBootStatus boot_selected(SelectedRuntimeRoot& root,
    SelectedOwnerLoop& loop,TaskHandle_t task) noexcept {
    return selected_runtime_boot(root,[task](std::uint32_t bits) noexcept {
        if(bits==owner_stop_bit)return signal_owner_stop(task);
        if(bits==owner_display_bit)return signal_owner_display(task);
        if(bits==owner_input_loss_bit)return signal_owner_input_loss(task);
        return false;
    },[&loop]() noexcept {return loop.try_advance();},
        [&root](char const* report) noexcept {return present_selected(root,report);});
}
}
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
    SelectedOwnerLoop loop(root,task,1000,5000);
    auto refuse=[&]() noexcept {root.close();std::puts("THERMION_SELECTED_RUNTIME REFUSED");};
    auto present=[&](char const* report) noexcept {return present_selected(root,report);};
    const auto boot=boot_selected(root,loop,task);
    if(boot!=SelectedBootStatus::ready){
        // The shared startup sequence has already retired the root.
        std::printf("THERMION_SELECTED_RUNTIME REFUSED boot=%u\n",static_cast<unsigned>(boot));
        report_boot_reset();
        return;
    }
    report_boot_reset();
    report_boot_heap();
    report_boot_stack();
    for(;;){
        const auto event=loop.advance();
        if(event.network.state==NetworkLoopState::input_lost||
           event.network.state==NetworkLoopState::notification_invalid){
            // The serialized owner already closed the root. No report or
            // automatic rearm; this is not physical STOP evidence.
            if(event.network.turn||event.network.wake||event.stop||event.display||root.owner_available()||!root.inhibited()){
                refuse();return;
            }
            std::puts(event.network.state==NetworkLoopState::input_lost?
                "THERMION_SELECTED_RUNTIME INPUT_LOST":"THERMION_SELECTED_RUNTIME NOTIFICATION_INVALID");
            return;
        }
        if(event.display){
            if(selected_runtime_present(root,event,present)!=SelectedPresentationStatus::presented){
                refuse();return;
            }
        }else if(!selected_runtime_event_ok(event)||!root.owner_available()||!root.inhibited()){
            refuse();return;
        }
    }
}
#endif
