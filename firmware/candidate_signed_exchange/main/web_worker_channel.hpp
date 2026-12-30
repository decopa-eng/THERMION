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
};
struct WebWorkerObservation {
    WebWorkerResult result{};
    // Diagnostic outcome/bytes survive late or stopped completion; never
    // promote them to an admitted operation or infer rollback/peer delivery.
    bool current{};
};
class WebWorkerChannel final {
    enum class Slot : std::uint32_t { idle, queued, working, done };
    static_assert(std::atomic<Slot>::is_always_lock_free);
    static_assert(std::atomic<WebWorkerStop>::is_always_lock_free);
    std::atomic<Slot> slot_{Slot::idle};
    std::atomic<WebWorkerStop> stop_{WebWorkerStop::running};
    WebWorkerCommand command_{};
    WebWorkerResult result_{};
    std::uint64_t high_water_{};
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
        std::span<std::uint8_t const> payload={}) noexcept {
        if(stop_state()!=WebWorkerStop::running||slot_.load(std::memory_order_acquire)!=Slot::idle||
           now>=cutoff||high_water_==std::numeric_limits<std::uint64_t>::max()||
           count>web_worker_capacity)return {};
        switch(op){
            case WebWorkerOp::open:case WebWorkerOp::accept:
                if(scope||count||!payload.empty())return {};
                break;
            case WebWorkerOp::release:
                if(!scope||count||!payload.empty())return {};
                break;
            case WebWorkerOp::read:
                if(!scope||!count||!payload.empty())return {};
                break;
            case WebWorkerOp::write:
                if(!scope||!count||payload.size()!=count)return {};
                break;
            default:return {};
        }
        command_={op,++high_water_,scope,now,cutoff,count,{}};
        for(std::size_t i=0;i<payload.size();++i)command_.bytes[i]=payload[i];
        slot_.store(Slot::queued,std::memory_order_release);
        return high_water_;
    }
    // Worker only. Claim even after STOP so queued work can be explicitly
    // refused. The worker must check stop_state and its clock before I/O.
    [[nodiscard]] std::optional<WebWorkerCommand> claim() noexcept {
        if(slot_.load(std::memory_order_acquire)!=Slot::queued)return {};
        slot_.store(Slot::working,std::memory_order_relaxed);
        return command_;
    }
    // Worker only. A wrong ticket/shape cannot release the slot. Result
    // publication is not an owner admission or a socket-release guarantee.
    [[nodiscard]] bool complete(WebWorkerResult const& r) noexcept {
        if(slot_.load(std::memory_order_relaxed)!=Slot::working||
           r.ticket!=command_.ticket||r.size>command_.size)return false;
        switch(r.outcome){
            case WebWorkerOutcome::accepted:
                switch(command_.op){
                    case WebWorkerOp::open:if(r.scope||!r.port||r.size)return false;break;
                    case WebWorkerOp::accept:if(!r.scope||r.port||r.size)return false;break;
                    case WebWorkerOp::read:case WebWorkerOp::write:
                        if(r.scope!=command_.scope||r.port||!r.size)return false;
                        break;
                    default:return false;
                }break;
            case WebWorkerOutcome::released:
                if(command_.op!=WebWorkerOp::release||r.scope!=command_.scope||r.port||r.size)return false;
                break;
            case WebWorkerOutcome::eof:
                if(command_.op!=WebWorkerOp::read||r.scope!=command_.scope||r.port||r.size)return false;
                break;
            case WebWorkerOutcome::would_block:
                if(command_.op!=WebWorkerOp::accept&&command_.op!=WebWorkerOp::read&&command_.op!=WebWorkerOp::write)return false;
                [[fallthrough]];
            case WebWorkerOutcome::refused:case WebWorkerOutcome::uncertain:
                if(r.scope!=command_.scope||r.port||r.size)return false;
                break;
            default:return false;
        }
        result_=r;
        slot_.store(Slot::done,std::memory_order_release);
        return true;
    }
    // Owner only. Only an exact ticket can consume the result. Recheck the
    // original epoch on the owner side, including missing/regressed clocks.
    [[nodiscard]] std::optional<WebWorkerObservation> take(std::uint64_t ticket,
        std::optional<std::uint64_t> now) noexcept {
        if(slot_.load(std::memory_order_acquire)!=Slot::done||ticket!=result_.ticket)return {};
        WebWorkerObservation o{result_,result_.outcome!=WebWorkerOutcome::uncertain&&
            stop_state()==WebWorkerStop::running&&now&&
            *now>=command_.submitted&&*now<command_.cutoff};
        // A late/missing/reversed clock or ambiguous operation permanently
        // retires this domain; no retry or slot reuse can mask wire effects.
        if(!o.current)request_stop();
        slot_.store(Slot::idle,std::memory_order_release);
        return o;
    }
    // Owner only. Irreversible; does not wait for a blocked worker.
    void request_stop() noexcept;
    [[nodiscard]] WebWorkerStop stop_state() const noexcept;
    // Worker only, after actual retirement of its complete resource domain.
    // A pending queued/working command must first receive a disposition.
    [[nodiscard]] bool acknowledge_stop(bool released) noexcept {
        if(stop_state()!=WebWorkerStop::requested)return false;
        auto const slot=slot_.load(std::memory_order_acquire);
        if(slot==Slot::queued||slot==Slot::working)return false;
        stop_.store(released?WebWorkerStop::released:WebWorkerStop::uncertain,
            std::memory_order_release);
        return true;
    }
};
}
