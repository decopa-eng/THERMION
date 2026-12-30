#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

namespace thm::qualification {
// Single owner and single worker, each serialized and nonreentrant. The
// channel and both participants must outlive all outstanding work. No task,
// socket, mutex, wait, allocation or borrowed payload crosses this boundary.
enum class WebWorkerOp : std::uint8_t { open, accept, read, write, release };
enum class WebWorkerOutcome : std::uint8_t {
    accepted, would_block, eof, released, refused, uncertain
};
enum class WebWorkerStop : std::uint32_t { running, requested, released, uncertain };
inline constexpr std::size_t web_worker_capacity=512;
struct WebWorkerCommand {
    WebWorkerOp op{};
    std::uint64_t ticket{},scope{},submitted{},cutoff{};
    std::size_t size{};
    std::array<std::uint8_t,web_worker_capacity> bytes{};
};
struct WebWorkerResult {
    std::uint64_t ticket{},scope{};
    WebWorkerOutcome outcome{WebWorkerOutcome::uncertain};
    std::uint16_t port{};
    std::size_t size{};
    std::array<std::uint8_t,web_worker_capacity> bytes{};
    bool worker_current{true};
};
struct WebWorkerObservation {
    WebWorkerResult result{};
    // Diagnostic outcome/bytes survive late or stopped completion; never
    // promote them to an admitted operation or infer rollback/peer delivery.
    bool current{};
};
class WebTcpWorker;
class WebWorkerChannel final {
    friend class WebTcpWorker;
    enum class Slot : std::uint32_t { idle, queued, working, done, quarantined };
    // C3 lacks a general atomic RMW guarantee. Only aligned 32-bit loads
    // and stores are used; target object audit rejects external atomic or
    // lock helpers. Host families retain the stronger compile-time check.
#ifndef ESP_PLATFORM
    static_assert(std::atomic<Slot>::is_always_lock_free);
    static_assert(std::atomic<WebWorkerStop>::is_always_lock_free);
#endif
    static_assert(sizeof(Slot)==4&&sizeof(WebWorkerStop)==4);
    std::atomic<Slot> slot_{Slot::idle};
    // Separate single-writer words: owner STOP can race a worker's
    // autonomous terminal publication but cannot overwrite it.
    std::atomic<WebWorkerStop> stop_{WebWorkerStop::running};
    std::atomic<WebWorkerStop> terminal_{WebWorkerStop::running};
    WebWorkerCommand command_{};
    WebWorkerResult result_{};
    std::uint64_t high_water_{};
    // Internal worker-only access. The command and result storage remain
    // exclusively claimed until complete() publishes done; no view escapes.
    [[nodiscard]] bool claim_slot() noexcept;
    // Worker only, after actual retirement. An exact stale diagnostic
    // remains available; no owner STOP or consumption is required.
    [[nodiscard]] bool retire_worker(bool released) noexcept;
public:
    explicit WebWorkerChannel(std::uint64_t high_water=0) noexcept:high_water_(high_water){}
    WebWorkerChannel(WebWorkerChannel const&)=delete;
    WebWorkerChannel& operator=(WebWorkerChannel const&)=delete;
    WebWorkerChannel(WebWorkerChannel&&)=delete;
    WebWorkerChannel& operator=(WebWorkerChannel&&)=delete;
    // Owner only. Fixed bound on work performed locally; no worker call.
    // Read requests carry a maximum count; write requests copy exact bytes.
    [[nodiscard]] std::optional<std::uint64_t> submit(WebWorkerOp op,std::uint64_t scope,
        std::uint64_t now,std::uint64_t cutoff,std::size_t count=0,
        std::span<std::uint8_t const> payload={}) noexcept;
    // Worker only. Claim even after STOP so queued work can be explicitly
    // refused. The worker must check stop_state and its clock before I/O.
    // Caller-owned copy; false leaves out unchanged. No borrowed view.
    [[nodiscard]] bool claim(WebWorkerCommand& out) noexcept;
    // Worker only. Rejected publication of a claimed command irreversibly
    // quarantines the slot; it cannot be repaired, released or reused.
    // Publication is not an owner admission or a socket-release guarantee.
    [[nodiscard]] bool complete(WebWorkerResult const& r) noexcept;
    // Owner-only non-consuming scheduling hint. Acquire the published
    // slot before reading its immutable ticket. No clock, authority,
    // outcome, cleanup or payload is observed; true includes stale results.
    [[nodiscard]] bool completion_ready(std::uint64_t ticket) const noexcept;
    // Exact original ticket only: terminal absence of a published result.
    // No result bytes, socket release or scheduler retirement is implied.
    [[nodiscard]] bool completion_rejected(std::uint64_t ticket) const noexcept;
    // Owner only. Only an exact ticket can consume the result. Recheck the
    // original epoch on the owner side, including missing/regressed clocks.
    // False leaves out unchanged; success copies the observation before
    // releasing the slot, so later submissions cannot modify it.
    [[nodiscard]] bool take(std::uint64_t ticket,
        std::optional<std::uint64_t> now,WebWorkerObservation& out) noexcept;
    // Owner only. Irreversible; does not wait for a blocked worker.
    void request_stop() noexcept;
    [[nodiscard]] WebWorkerStop stop_state() const noexcept;
    // Worker only, after actual retirement of its complete resource domain.
    // A pending queued/working command must first receive a disposition.
    [[nodiscard]] bool acknowledge_stop(bool released) noexcept;
};
}
