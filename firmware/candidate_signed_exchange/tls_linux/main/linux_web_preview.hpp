#pragma once
#include "web_provider.hpp"
#include "platform_clock.hpp"
namespace thm::qualification {
// SDK Linux / POSIX qualification only. The trusted serialized fixture owns
// request classification, admission and unique nonzero generations. No
// listener, parser, external transport, radio or product admission here.
struct LinuxPreviewAdmission {
    void* context{};
    bool (*check)(void*) noexcept{};
};
class LinuxWebPreview final {
    int fd_{-1};
    const WebTransferScope scope_;
    const WebTransferBudget budget_;
    const LinuxPreviewAdmission admission_;
    candidate::NetworkTick start_{},last_{},progress_{};
    bool progress_pending_{};
    WebCleanup unbound_cleanup_{WebCleanup::unbound};
    std::optional<WebPreviewProvider> provider_{};
    std::optional<WebPreviewTransport> transport_{};
    [[nodiscard]] std::optional<candidate::NetworkTick> sample() noexcept;
    [[nodiscard]] bool within(std::optional<candidate::NetworkTick>,candidate::NetworkTick) const noexcept;
    [[nodiscard]] WebProviderRelease release() noexcept;
    static bool valid_now(void*,WebTransferScope) noexcept;
    static WebRawWrite send(void*,WebTransferScope,std::span<std::byte const>) noexcept;
    static WebProviderRelease close(void*,WebTransferScope,WebClose) noexcept;
public:
    // Transfer the sole descriptor even on refusal; caller's fd becomes -1.
    // No descriptor aliases or asynchronous callbacks may survive transfer.
    // One object, one request, one scope, no rebinding or retry of close.
    LinuxWebPreview(int& owned_fd,WebTransferScope,WebTransferBudget,
        WebPreviewPlan const&,LinuxPreviewAdmission) noexcept;
    ~LinuxWebPreview() noexcept;
    LinuxWebPreview(LinuxWebPreview const&)=delete;
    LinuxWebPreview& operator=(LinuxWebPreview const&)=delete;
    LinuxWebPreview(LinuxWebPreview&&)=delete;
    LinuxWebPreview& operator=(LinuxWebPreview&&)=delete;
    [[nodiscard]] bool ready() const noexcept{return transport_.has_value()&&fd_>=0;}
    [[nodiscard]] WebStep step(WebTransferScope) noexcept;
    void cancel(WebTransferScope) noexcept;
    [[nodiscard]] WebLifecycleEnd end() const noexcept {
        return transport_?transport_->end():WebLifecycleEnd::faulted;
    }
    [[nodiscard]] WebCleanup cleanup() const noexcept {
        return transport_?transport_->cleanup():unbound_cleanup_;
    }
    [[nodiscard]] std::size_t acknowledged() const noexcept {
        return transport_?transport_->acknowledged():0;
    }
};
}
