#include "selected_runtime.hpp"
#include "sdk_network_owner_loop.hpp"
#include <cstdio>
#ifdef ESP_PLATFORM
#include "esp_system.h"
#ifndef THERMION_SELECTED_BOOT_METRICS
#error "Selected target must declare boot metrics policy"
#endif
#if THERMION_SELECTED_BOOT_METRICS != 0 && THERMION_SELECTED_BOOT_METRICS != 1
#error "Invalid selected boot metrics policy"
#endif
#if THERMION_SELECTED_BOOT_METRICS
#include "sdk_resource_sample.hpp"
#include "selected_boot_metrics.hpp"
#endif
namespace {
// One raw SDK reset-cause observation; not a verified prior fault, boot
// attestation, electrical diagnosis, or permission to resume operation.
[[gnu::noinline]] void report_boot_reset() noexcept {
    std::printf("THERMION_SELECTED_RESET scope=raw_sdk_observation reason=%u\n",
                static_cast<unsigned>(esp_reset_reason()));
}
#if THERMION_SELECTED_BOOT_METRICS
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
// Share the identical metric format across the two overlapping pools.
// Both lines carry the same pair elapsed time; never sum their values.
// Keep the helper separate to measure its compiler frame explicitly.
// The exact lane and scope prefix is static: one variadic argument instead
// of two, with the same diagnostic line bytes.
[[gnu::noinline]] void report_heap_sample(char const* prefix,
    thm::ResourceSample const& sample,unsigned elapsed,unsigned pair_elapsed) noexcept {
    std::printf("%s phase=inhibited_boot "
                "free_bytes=%zu allocated_bytes=%zu largest_free_block=%zu "
                "sum_per_heap_minimum_free_bytes=%zu elapsed_us=%u pair_elapsed_us=%u\n",
                prefix,sample.free_bytes,sample.allocated_bytes,sample.largest_free_block,
                sample.minimum_free_bytes,
                elapsed,pair_elapsed);
}
// One sequential diagnostic pair after logical STOP, before idle.
// DMA is an overlapping subset, not additional memory. The shared 10 ms
// budget is checked after each SDK traversal, not a hard runtime bound.
// No partial metrics, extra task, periodic polling or heap-minimum reset.
[[gnu::noinline]] void report_boot_heap() noexcept {
    thm::HeapPairSample pair{};
    if(thm::sample_internal_heap_pair(pair,thm::qualification::selected_boot_heap_budget_us)!=thm::HeapPairStatus::sampled){
        std::printf("THERMION_SELECTED_HEAP unavailable pair_status=%u status=%u\n",
                    static_cast<unsigned>(pair.status),static_cast<unsigned>(pair.detail));
        return;
    }
    thm::qualification::SelectedBootHeapElapsed elapsed{};
    if(pair.internal.status!=thm::ResourceSampleStatus::sampled||
       pair.dma.status!=thm::ResourceSampleStatus::sampled||
       !thm::qualification::selected_boot_heap_elapsed(pair.internal.began_us,pair.internal.ended_us,
           pair.dma.began_us,pair.dma.ended_us,elapsed)){
        std::puts("THERMION_SELECTED_HEAP unavailable invalid_timing");
        return;
    }
    report_heap_sample("THERMION_SELECTED_HEAP scope=global_internal_8bit",pair.internal,
                       elapsed.internal_us,elapsed.pair_us);
    report_heap_sample("THERMION_SELECTED_HEAP_DMA scope=internal_dma_8bit_subset",pair.dma,
                       elapsed.dma_us,elapsed.pair_us);
}
#endif
}
// Separate, explicitly selected non-actuating image. No fixture main,
// GPIO, station initialization, NVS initialization, key or OTA mutation.
// No external producers are admitted yet. The only initial requests are
// boot-local logical STOP, presentation and status, followed by one
// explicitly staged steady-state handoff diagnostic; then the owner blocks. This is not a Panda Breath release image.
extern "C" void app_main(){
    using namespace thm::qualification;
    // Boot-lifetime storage instead of putting the full root on the task stack.
    static SelectedRuntimeRoot root;
    const auto task=xTaskGetCurrentTaskHandle();
    SdkNetworkOwnerLoop loop(root,task,1000,5000);
    auto present=[&](char const* report) noexcept {
        return selected_runtime_publish(root,report);
    };
    SelectedRuntimeOwnerSession session(root,loop);
    auto post=[&](std::uint32_t bits) noexcept {
        if(bits==owner_stop_bit)return signal_owner_stop(task);
        if(bits==owner_display_bit)return signal_owner_display(task);
        if(bits==owner_input_loss_bit)return signal_owner_input_loss(task);
        return false;
    };
    const auto boot=session.startup(post,present,SelectedStatusSink{nullptr,selected_runtime_publish_status});
    if(boot!=SelectedBootStatus::ready){
        // The shared startup sequence has already retired the root.
        std::printf("THERMION_SELECTED_RUNTIME REFUSED boot=%u\n",static_cast<unsigned>(boot));
        report_boot_reset();
        return;
    }
    report_boot_reset();
#if THERMION_SELECTED_BOOT_METRICS
    report_boot_heap();
    report_boot_stack();
#endif
    // Shared bounded handoff: presentation, status GET, static HEAD metadata.
    // A priority-cancelled or failed publication is not successful delivery.
    const SelectedStatusSink steady_sink{nullptr,selected_runtime_publish_steady_status};
    const SelectedPreviewSink preview_sink{nullptr,selected_runtime_publish_steady_preview};
    if(!selected_runtime_handoff(session,post,present,steady_sink,preview_sink)){
        std::puts("THERMION_SELECTED_RUNTIME REFUSED handoff");return;
    }
    if(!selected_runtime_publish_application(root)){
        root.close();std::puts("THERMION_SELECTED_RUNTIME REFUSED application_manifest");return;
    }
    for(;;){
        switch(session.advance(present,steady_sink,preview_sink)){
        case SelectedOwnerDisposition::keep_running:break;
        case SelectedOwnerDisposition::input_lost:
            std::puts("THERMION_SELECTED_RUNTIME INPUT_LOST");return;
        case SelectedOwnerDisposition::notification_invalid:
            std::puts("THERMION_SELECTED_RUNTIME NOTIFICATION_INVALID");return;
        case SelectedOwnerDisposition::clock_failed:
            std::puts("THERMION_SELECTED_RUNTIME CLOCK_FAILED");return;
        case SelectedOwnerDisposition::refused:
            std::puts("THERMION_SELECTED_RUNTIME REFUSED");return;
        }
    }
}
#endif
